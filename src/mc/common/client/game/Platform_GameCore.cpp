#include "Platform_GameCore.h"

SDK::MinecraftGame* SDK::Platform_GameCore::getMinecraftGame() {
    const auto gameHolder = hat::member_at<void*>(this, 0x20);
    return gameHolder ? hat::member_at<MinecraftGame*>(gameHolder, 0x48) : nullptr;
}

SDK::GameCore* SDK::Platform_GameCore::getGameCore() {
    return hat::member_at<GameCore*>(this, 0x78);
}

SDK::Platform_GameCore* SDK::Platform_GameCore::get() {
    // 1.26.70: *(global + 8) is no longer the platform object (it points at read-only vtable data), so following it
    // crashed on startup. Nothing may rely on this chain until the new layout is found.
    return nullptr;
}
