#pragma once
#include "../Hook.h"
#include "mc/common/client/game/MinecraftGame.h"

class MinecraftGameHooks : public HookGroup {
    static void __fastcall onDeviceLost(SDK::MinecraftGame* game);
    static void __fastcall _update(SDK::MinecraftGame* game);

public:
    MinecraftGameHooks();

    // The ClientInstance / MinecraftGame pointers are captured by hooks, so these two must be live before Latite
    // finishes loading. They only capture until setDispatchEnabled(true) is called.
    static void enableCaptureHooks();
    static void setDispatchEnabled(bool enabled);
};
