#include "DXHooks.h"
#include "client/Latite.h"
#include "client/render/Renderer.h"
#include "pch.h"

namespace {
    typedef HRESULT(WINAPI* CreateSwapChainForHWND_t)(IDXGIFactory2*, IUnknown*, HWND, const DXGI_SWAP_CHAIN_DESC1*,
                                                      const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*, IDXGIOutput*,
                                                      IDXGISwapChain1**);

    bool tearingSupported = false;
    bool isForceDisableVSync = false;
    std::shared_ptr<Hook> PresentHook;
    std::shared_ptr<Hook> ResizeBuffersHook;
    std::shared_ptr<Hook> ResizeBuffers3Hook;
    std::shared_ptr<Hook> ExecuteCommandListsHook;
    CreateSwapChainForHWND_t origCreateSwapChain = nullptr;

    constexpr UINT TearingPresentFlag = static_cast<UINT>(DXGI_PRESENT_ALLOW_TEARING);

    bool isFlipModel(DXGI_SWAP_EFFECT swapEffect) {
        return swapEffect == DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL || swapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD;
    }

    bool canPresentWithTearing(IDXGISwapChain* chain, UINT existingPresentFlags) {
        if (!tearingSupported || !chain) return false;

        // Minecraft normally presents with either no flags or DXGI_PRESENT_RESTART. Avoid combining tearing with
        // unrelated presentation modes; support for those combinations varies between DXGI implementations.
        if ((existingPresentFlags & ~TearingPresentFlag) != 0) return false;

        DXGI_SWAP_CHAIN_DESC desc {};
        if (FAILED(chain->GetDesc(&desc)) || (desc.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) == 0 ||
            !isFlipModel(desc.SwapEffect)) {
            return false;
        }

        BOOL isFullscreen = FALSE;
        return SUCCEEDED(chain->GetFullscreenState(&isFullscreen, nullptr)) && !isFullscreen;
    }

    HRESULT SwapChainPresentImpl(IDXGISwapChain* chain, UINT syncInterval, UINT flags) {
        auto& renderer = Latite::getRenderer();
        bool isGameSwapChain = false;
        if (Latite::get().isEjectReadyForRenderThread()) {
            auto lock = renderer.lock();
            Latite::get().completeEjectFromRenderThread();
        } else if (!Latite::get().isEjectQueued() && !renderer.isResizeInProgress()) {
            auto lock = renderer.lock();
            if (!renderer.isResizeInProgress()) {
                if (renderer.hasInitialized()) {
                    renderer.render();
                } else {
                    renderer.init(chain);
                }

                isGameSwapChain = renderer.isGameSwapChain(chain);
            }
        }

        using PresentFunction = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
        auto originalPresent = PresentHook ? PresentHook->oFunc<PresentFunction>() : nullptr;
        if (!originalPresent) return DXGI_ERROR_INVALID_CALL;

        if (!isForceDisableVSync || !isGameSwapChain || (flags & DXGI_PRESENT_TEST) != 0) {
            return originalPresent(chain, syncInterval, flags);
        }

        UINT presentFlags = flags & ~TearingPresentFlag;
        if (canPresentWithTearing(chain, flags)) {
            presentFlags |= TearingPresentFlag;
        }

        HRESULT result = originalPresent(chain, 0, presentFlags);
        if (result != DXGI_ERROR_INVALID_CALL || (syncInterval == 0 && presentFlags == flags)) {
            return result;
        }

        if ((presentFlags & TearingPresentFlag) != 0) {
            presentFlags &= ~TearingPresentFlag;
            result = originalPresent(chain, 0, presentFlags);
            if (result != DXGI_ERROR_INVALID_CALL) return result;
        }

        return originalPresent(chain, syncInterval, flags);
    }

    struct SwapChainPresentContext {
        IDXGISwapChain* chain;
        UINT syncInterval;
        UINT flags;
    };

    std::uintptr_t __cdecl SwapChainPresentSehThunk(void* rawContext) {
        auto* call = static_cast<SwapChainPresentContext*>(rawContext);
        return static_cast<std::uint32_t>(SwapChainPresentImpl(call->chain, call->syncInterval, call->flags));
    }

    HRESULT CreateSwapChainImpl(IDXGIFactory2* factory, IUnknown* device, HWND hwnd,
                                const DXGI_SWAP_CHAIN_DESC1* desc,
                                const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreenDesc,
                                IDXGIOutput* output, IDXGISwapChain1** swapChain) {
        if (device) {
            ComPtr<ID3D12CommandQueue> queue;
            if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&queue))) && queue) {
                auto lock = Latite::getRenderer().lock();
                Latite::getRenderer().setCommandQueue(queue.Get());
            }
        }

        return origCreateSwapChain ? origCreateSwapChain(factory, device, hwnd, desc, fullscreenDesc, output, swapChain)
                                   : E_FAIL;
    }

    struct CreateSwapChainContext {
        IDXGIFactory2* factory;
        IUnknown* device;
        HWND hwnd;
        const DXGI_SWAP_CHAIN_DESC1* desc;
        const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreenDesc;
        IDXGIOutput* output;
        IDXGISwapChain1** swapChain;
    };

    std::uintptr_t __cdecl CreateSwapChainSehThunk(void* rawContext) {
        auto* call = static_cast<CreateSwapChainContext*>(rawContext);
        return static_cast<std::uint32_t>(CreateSwapChainImpl(call->factory, call->device, call->hwnd, call->desc,
                                                               call->fullscreenDesc, call->output, call->swapChain));
    }

    using ResizeBuffersFunction = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

    struct ResizeBuffersContext {
        IDXGISwapChain* chain;
        UINT bufferCount;
        UINT width;
        UINT height;
        DXGI_FORMAT format;
        UINT flags;
    };

    HRESULT ResizeBuffersImpl(ResizeBuffersContext* call) {
        Latite::getRenderer().beginResize();
        auto original = ResizeBuffersHook ? ResizeBuffersHook->oFunc<ResizeBuffersFunction>() : nullptr;
        const HRESULT result = original ? original(call->chain, call->bufferCount, call->width, call->height,
                                                    call->format, call->flags)
                                        : DXGI_ERROR_INVALID_CALL;
        Latite::getRenderer().endResize();
        return result;
    }

    std::uintptr_t __cdecl ResizeBuffersSehThunk(void* rawContext) {
        return static_cast<std::uint32_t>(ResizeBuffersImpl(static_cast<ResizeBuffersContext*>(rawContext)));
    }

    using ResizeBuffers1Function =
        HRESULT(__stdcall*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT*, IUnknown* const*);

    struct ResizeBuffers1Context {
        IDXGISwapChain3* chain;
        UINT bufferCount;
        UINT width;
        UINT height;
        DXGI_FORMAT format;
        UINT flags;
        const UINT* creationNodeMask;
        IUnknown* const* presentQueue;
    };

    HRESULT ResizeBuffers1Impl(ResizeBuffers1Context* call) {
        Latite::getRenderer().beginResize();
        auto original = ResizeBuffers3Hook ? ResizeBuffers3Hook->oFunc<ResizeBuffers1Function>() : nullptr;
        const HRESULT result =
            original ? original(call->chain, call->bufferCount, call->width, call->height, call->format, call->flags,
                                call->creationNodeMask, call->presentQueue)
                     : DXGI_ERROR_INVALID_CALL;
        Latite::getRenderer().endResize();
        return result;
    }

    std::uintptr_t __cdecl ResizeBuffers1SehThunk(void* rawContext) {
        return static_cast<std::uint32_t>(ResizeBuffers1Impl(static_cast<ResizeBuffers1Context*>(rawContext)));
    }

    using ExecuteCommandListsFunction = void(__stdcall*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);

    struct ExecuteCommandListsContext {
        ID3D12CommandQueue* queue;
        UINT commandListCount;
        ID3D12CommandList* const* commandLists;
    };

    void ExecuteCommandListsImpl(ExecuteCommandListsContext* call) {
        if (call->queue) {
            auto desc = call->queue->GetDesc();
            if (desc.Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
                auto lock = Latite::getRenderer().lock();
                Latite::getRenderer().setCommandQueue(call->queue);
            }
        }

        auto original = ExecuteCommandListsHook ? ExecuteCommandListsHook->oFunc<ExecuteCommandListsFunction>()
                                                : nullptr;
        if (original) original(call->queue, call->commandListCount, call->commandLists);
    }

    void __cdecl ExecuteCommandListsSehThunk(void* rawContext) {
        ExecuteCommandListsImpl(static_cast<ExecuteCommandListsContext*>(rawContext));
    }
}

void DXHooks::CheckForceDisableVSync() {
    isForceDisableVSync = Latite::get().shouldForceDisableVSync();
}

void DXHooks::CheckTearingSupport() {
    tearingSupported = false;

    ComPtr<IDXGIFactory4> factory4;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory4)))) return;

    ComPtr<IDXGIFactory5> factory5;
    if (FAILED(factory4.As(&factory5))) return;

    BOOL allowTearing = FALSE;
    tearingSupported = SUCCEEDED(factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing,
                                                               sizeof(allowTearing))) &&
                       allowTearing;
}

HRESULT WINAPI DXHooks::CreateSwapChainForHWNDHook(IDXGIFactory2* factory, IUnknown* device, HWND hwnd,
                                                   const DXGI_SWAP_CHAIN_DESC1* desc,
                                                   const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFullscreenDesc,
                                                   IDXGIOutput* output, IDXGISwapChain1** swapChain) {
    CreateSwapChainContext call { factory, device, hwnd, desc, pFullscreenDesc, output, swapChain };
#ifdef LATITE_CRASH_REPORTING
    const auto result = DebugExceptionHandler::RunWithSehGuard(
        CreateSwapChainSehThunk, &call, "Caught SEH exception in IDXGIFactory2::CreateSwapChainForHwnd hook");
    return static_cast<HRESULT>(static_cast<std::uint32_t>(result));
#else
    return CreateSwapChainImpl(factory, device, hwnd, desc, pFullscreenDesc, output, swapChain);
#endif
}

HRESULT __stdcall DXHooks::SwapChain_Present(IDXGISwapChain* chain, UINT SyncInterval, UINT Flags) {
    SwapChainPresentContext call { chain, SyncInterval, Flags };
#ifdef LATITE_CRASH_REPORTING
    const auto result = DebugExceptionHandler::RunWithSehGuard(SwapChainPresentSehThunk, &call,
                                                               "Caught SEH exception in IDXGISwapChain::Present hook");
    return static_cast<HRESULT>(static_cast<std::uint32_t>(result));
#else
    return SwapChainPresentImpl(chain, SyncInterval, Flags);
#endif
}

HRESULT __stdcall DXHooks::SwapChain_ResizeBuffers(IDXGISwapChain* chain, UINT BufferCount, UINT Width, UINT Height,
                                                   DXGI_FORMAT NewFormat, UINT SwapChainFlags) {
    ResizeBuffersContext call { chain, BufferCount, Width, Height, NewFormat, SwapChainFlags };
#ifdef LATITE_CRASH_REPORTING
    const auto result = DebugExceptionHandler::RunWithSehGuard(
        ResizeBuffersSehThunk, &call, "Caught SEH exception in IDXGISwapChain::ResizeBuffers hook");
    return static_cast<HRESULT>(static_cast<std::uint32_t>(result));
#else
    return ResizeBuffersImpl(&call);
#endif
}

HRESULT __stdcall DXHooks::SwapChain3_ResizeBuffers1(IDXGISwapChain3* chain, UINT BufferCount, UINT Width, UINT Height,
                                                     DXGI_FORMAT NewFormat, UINT SwapChainFlags,
                                                     const UINT* pCreationNodeMask, IUnknown* const* ppPresentQueue) {
    ResizeBuffers1Context call { chain, BufferCount, Width, Height, NewFormat, SwapChainFlags, pCreationNodeMask,
                                 ppPresentQueue };
#ifdef LATITE_CRASH_REPORTING
    const auto result = DebugExceptionHandler::RunWithSehGuard(
        ResizeBuffers1SehThunk, &call, "Caught SEH exception in IDXGISwapChain3::ResizeBuffers1 hook");
    return static_cast<HRESULT>(static_cast<std::uint32_t>(result));
#else
    return ResizeBuffers1Impl(&call);
#endif
}

HRESULT __stdcall DXHooks::CommandQueue_ExecuteCommandLists(ID3D12CommandQueue* queue, UINT NumCommandLists,
                                                            ID3D12CommandList* const* ppCommandLists) {
    ExecuteCommandListsContext call { queue, NumCommandLists, ppCommandLists };
#ifdef LATITE_CRASH_REPORTING
    DebugExceptionHandler::RunVoidWithSehGuard(
        ExecuteCommandListsSehThunk, &call, "Caught SEH exception in ID3D12CommandQueue::ExecuteCommandLists hook");
#else
    ExecuteCommandListsImpl(&call);
#endif
    return S_OK;
}

DXHooks::DXHooks()
    : HookGroup("DirectX") {
    ComPtr<IDXGIFactory> factory;
    ComPtr<IDXGISwapChain> swapChain;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D12Device> device12;
    ComPtr<ID3D11DeviceContext> dctx;
    ComPtr<ID3D12CommandQueue> cqueue;

    DXHooks::CheckForceDisableVSync();
    DXHooks::CheckTearingSupport();

    ThrowIfFailed(CreateDXGIFactory(IID_PPV_ARGS(&factory)));
    ThrowIfFailed(factory->EnumAdapters(0, adapter.GetAddressOf()));

    DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
    swapChainDesc.BufferCount = 2;
    swapChainDesc.BufferDesc.Width = 100;
    swapChainDesc.BufferDesc.Height = 100;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    WNDCLASSEXW wnd { 0 };
    ZeroMemory(&wnd, sizeof(WNDCLASSEX));

    wnd.cbSize = sizeof(WNDCLASSEX);
    wnd.hInstance = Latite::get().dllInst;
    wnd.lpszClassName = L"dummywnd";
    wnd.lpfnWndProc = DefWindowProc;
    wnd.lpszMenuName = 0;
    wnd.style = CS_SAVEBITS | CS_DROPSHADOW;

    RegisterClassExW(&wnd);

    HWND hWnd = CreateWindowExW(0, L"dummywnd", L"hi", WS_MINIMIZEBOX, 0, 0, 100, 100, nullptr, nullptr,
                                Latite::get().dllInst, nullptr);

    swapChainDesc.OutputWindow = hWnd;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.Windowed = TRUE;

    D3D_FEATURE_LEVEL lvl[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };

    D3D_FEATURE_LEVEL featureLevel;
    auto hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, lvl, 2, D3D11_SDK_VERSION,
                                            &swapChainDesc, swapChain.GetAddressOf(), device.GetAddressOf(),
                                            &featureLevel, dctx.GetAddressOf());

    uintptr_t* vftable = *reinterpret_cast<uintptr_t**>(swapChain.Get());
    uintptr_t* cqueueVftable = nullptr;

    {
        // DX12 only
        //
        //  dummy device
        if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device12)))) {
            D3D12_COMMAND_QUEUE_DESC queueDesc = {};
            queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
            queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

            ThrowIfFailed(device12->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&cqueue)));
            cqueueVftable = *reinterpret_cast<uintptr_t**>(cqueue.Get());
        }
    }

    DestroyWindow(hWnd);
    UnregisterClassW(L"dummywnd", Latite::get().dllInst);

    ComPtr<IDXGIFactory2> factory2;
    if (SUCCEEDED(factory.As(&factory2))) {
        void** vtable = *(void***)factory2.Get();
        MH_CreateHook(vtable[15], DXHooks::CreateSwapChainForHWNDHook, (void**)&origCreateSwapChain);
        MH_EnableHook(vtable[15]);
    }

    PresentHook = addHook(vftable[8], SwapChain_Present, "IDXGISwapChain::Present");

    // We need both ResizeBuffers hooks as DX11 uses IDXGISwapChain::ResizeBuffers and DX12 uses
    // IDXGISwapChain3::ResizeBuffers1
    ResizeBuffersHook = addHook(vftable[13], SwapChain_ResizeBuffers, "IDXGISwapChain::ResizeBuffers");
    ResizeBuffers3Hook = addHook(vftable[39], SwapChain3_ResizeBuffers1, "IDXGISwapChain3::ResizeBuffers1");

    // Needed for D3D11On12 for DX12
    if (cqueueVftable)
        ExecuteCommandListsHook =
            addHook(cqueueVftable[10], CommandQueue_ExecuteCommandLists, "ID3D12CommandQueue::executeCommandLists");
    PresentHook->enable();
    ResizeBuffersHook->enable();
    ResizeBuffers3Hook->enable();
    if (cqueueVftable) ExecuteCommandListsHook->enable();
}
