#include "pch.h"
#include "MinecraftGameHooks.h"
#include "client/event/events/AppSuspendedEvent.h"
#include "client/event/events/UpdateEvent.h"
#include "client/event/Eventing.h"
#include "client/script/PluginManager.h"
#include "client/Latite.h"
#include "mc/common/client/game/ClientInstance.h"
#include <atomic>

namespace {
    std::shared_ptr<Hook> onDeviceLostHook;
    std::shared_ptr<Hook> _updateHook;
    std::shared_ptr<Hook> getLocalPlayerCaptureHook;
    std::atomic<bool> dispatchEnabled { false };

    void* __fastcall getLocalPlayerCapture(SDK::ClientInstance* instance) {
        SDK::ClientInstance::capture(instance);
        return getLocalPlayerCaptureHook->oFunc<decltype(&getLocalPlayerCapture)>()(instance);
    }

    void __fastcall updateImpl(SDK::MinecraftGame* game) {
        BEGIN_ERROR_HANDLER
        static std::atomic<bool> firstDispatch { true };
        SDK::MinecraftGame::capture(game);
        _updateHook->oFunc<decltype(&updateImpl)>()(game);
        if (!dispatchEnabled.load(std::memory_order_acquire)) return;
        const bool traceThisUpdate = firstDispatch.exchange(false, std::memory_order_acq_rel);
        if (traceThisUpdate) Logger::Info("[GameHook] First MinecraftGame::_update dispatch entered after vanilla update.");
        UpdateEvent ev {};

        {
            PluginManager::Event sev { L"renderDX", {}, false };
            Latite::getPluginManager().dispatchEvent(sev);
        }

        Eventing::get().dispatch(ev);
        if (traceThisUpdate) Logger::Info("[GameHook] First UpdateEvent dispatch completed.");
        END_ERROR_HANDLER
    }

#ifdef LATITE_CRASH_REPORTING
    void __cdecl updateSehThunk(void* context) {
        updateImpl(static_cast<SDK::MinecraftGame*>(context));
    }
#endif
}

void MinecraftGameHooks::onDeviceLost(SDK::MinecraftGame* game) {
    FocusLostEvent ev {};

    if (Eventing::get().dispatch(ev)) return;

    onDeviceLostHook->oFunc<decltype(&onDeviceLost)>()(game);
}

void __fastcall MinecraftGameHooks::_update(SDK::MinecraftGame* game) {
#ifdef LATITE_CRASH_REPORTING
    DebugExceptionHandler::RunVoidWithSehGuard(updateSehThunk, game,
                                               "Caught SEH exception in MinecraftGame::_update hook");
#else
    updateImpl(game);
#endif
}

MinecraftGameHooks::MinecraftGameHooks() {
    onDeviceLostHook =
        addHook(Signatures::MinecraftGame_onDeviceLost.result, onDeviceLost, "MinecraftGame::onDeviceLost");
    _updateHook = addHook(Signatures::MinecraftGame__update.result, _update, "MinecraftGame::_update");
    getLocalPlayerCaptureHook = addHook(Signatures::ClientInstance_getLocalPlayer.result, getLocalPlayerCapture,
                                        "ClientInstance::getLocalPlayer");
}

void MinecraftGameHooks::enableCaptureHooks() {
    if (_updateHook && Signatures::MinecraftGame__update.result) _updateHook->enable();
    if (getLocalPlayerCaptureHook && Signatures::ClientInstance_getLocalPlayer.result)
        getLocalPlayerCaptureHook->enable();
}

void MinecraftGameHooks::setDispatchEnabled(bool enabled) {
    dispatchEnabled.store(enabled, std::memory_order_release);
}
