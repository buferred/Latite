#include "pch.h"
#include "ScreenViewHooks.h"
#include "PacketHooks.h"
#include "client/event/Eventing.h"
#include "client/event/events/RenderLayerEvent.h"
#include "client/event/events/RenderGameEvent.h"
#include "mc/common/client/gui/controls/VisualTree.h"
#include "mc/common/client/gui/controls/UIControl.h"
#include "../Hooks.h"
#include <client/script/PluginManager.h>

namespace {
    std::shared_ptr<Hook> setupAndRenderHook;
}

namespace {
    struct ScreenViewSetupAndRenderContext {
        SDK::ScreenView* view;
        void* context;
    };

    void __cdecl setupAndRenderImpl(void* rawContext) {
        auto* call = static_cast<ScreenViewSetupAndRenderContext*>(rawContext);
        auto* view = call->view;
        void* ctx = call->context;

        using SetupAndRenderFunc = void(__fastcall*)(SDK::ScreenView*, void*);
        setupAndRenderHook->oFunc<SetupAndRenderFunc>()(view, ctx);

        if (view && ctx) {
            RenderLayerEvent ev { view, reinterpret_cast<SDK::MinecraftUIRenderContext*>(ctx) };
            Eventing::get().dispatch(ev);
        }

        if (view && view->visualTree && view->visualTree->rootControl &&
            view->visualTree->rootControl->name == "debug_screen") {
            PluginManager::Event ev { L"render2d", {}, false };
            Latite::getPluginManager().dispatchEvent(ev);
        }

        static bool hasInitPacketSender = false;
        if (!hasInitPacketSender) {
            if (auto* clientInstance = SDK::ClientInstance::get()) {
                auto& packetHooks = Latite::getHooks().get<PacketHooks>();
                hasInitPacketSender = packetHooks.initPacketSender(clientInstance->packetSender);
            }
        }

        RenderGameEvent evt {};
        Eventing::get().dispatch(evt);
    }
}

void __fastcall ScreenViewHooks::setupAndRender(SDK::ScreenView* view, void* ctx) {
    ScreenViewSetupAndRenderContext call { view, ctx };
#ifdef LATITE_CRASH_REPORTING
    DebugExceptionHandler::RunVoidWithSehGuard(setupAndRenderImpl, &call,
                                               "Caught SEH exception in ScreenView::setupAndRender hook");
#else
    setupAndRenderImpl(&call);
#endif
}

ScreenViewHooks::ScreenViewHooks()
    : HookGroup("ScreenView") {
    setupAndRenderHook =
        addHook(Signatures::ScreenView_setupAndRender.result, setupAndRender, "ScreenView::setupAndRender");
}
