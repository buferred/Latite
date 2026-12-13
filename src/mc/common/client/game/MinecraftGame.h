#pragma once
#include "mc/Util.h"
#include "util/memory.h"
#include <string>
#include <atomic>

#include "mc/common/client/renderer/GameRenderer.h"

namespace SDK {
    class MinecraftGame {
    public:
        bool isCursorGrabbed();

        CLASS_FIELD(GameRenderer*, gameRenderer, 0x1628);

        class FontRepository* getFontRepository();

        class ClientInstance* getPrimaryClientInstance();

        // MinecraftGame is captured from the MinecraftGame::_update hook, the old Platform_GameCore chain is gone.
        static MinecraftGame* get() noexcept;
        static void capture(MinecraftGame* game) noexcept;
    };
}
