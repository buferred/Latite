#include "pch.h"
#include "LevelRendererHooks.h"
#include "client/event/Eventing.h"
#include "client/event/events/RenderLevelEvent.h"
#include "client/render/Renderer.h"
#include "client/Latite.h"

namespace {
    std::shared_ptr<Hook> renderLevelHook;

    struct RenderLevelCall {
        SDK::LevelRenderer* levelRenderer;
        SDK::ScreenContext* screenContext;
        void* unknown;
    };

    void __cdecl renderLevelImpl(void* rawContext) {
        auto* call = static_cast<RenderLevelCall*>(rawContext);
        auto* lvl = call->levelRenderer;
        auto* scn = call->screenContext;

        SDK::ScreenContext::instance3d = scn;

        {
            PluginManager::Event ev { L"render3d", {}, true };
            if (Latite::getPluginManager().dispatchEvent(ev)) return;
        }

        using RenderLevelFunction = void(__fastcall*)(SDK::LevelRenderer*, SDK::ScreenContext*, void*);
        auto original = renderLevelHook->oFunc<RenderLevelFunction>();
        if (original) original(lvl, scn, call->unknown);

        RenderLevelEvent ev { lvl, scn };
        Eventing::get().dispatch(ev);
    }
}

void LevelRendererHooks::LevelRenderer_renderLevel(SDK::LevelRenderer* lvl, SDK::ScreenContext* scn, void* unk) {
    RenderLevelCall call { lvl, scn, unk };
#ifdef LATITE_CRASH_REPORTING
    DebugExceptionHandler::RunVoidWithSehGuard(renderLevelImpl, &call,
                                               "Caught SEH exception in LevelRenderer::renderLevel hook");
#else
    renderLevelImpl(&call);
#endif
}

LevelRendererHooks::LevelRendererHooks() {
    renderLevelHook =
        addHook(Signatures::LevelRenderer_renderLevel.result, LevelRenderer_renderLevel, "LevelRenderer::renderLevel");
}
