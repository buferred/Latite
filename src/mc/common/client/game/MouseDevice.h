#pragma once

#include "MouseAction.h"
#include "util/LMath.h"

namespace SDK {
    class MouseDevice {
    public:
        int16_t clickX;
        int16_t clickY;
        int16_t x;
        int16_t y;
        int16_t dx;
        int16_t dy;
        int16_t xOld;
        int16_t yOld;
        bool buttonStates[7];
        std::vector<MouseAction> inputs;
        int32_t firstMovementType;

        static Vec2 getCursorPosition() noexcept;
        static void updateCursorPosition(float x, float y) noexcept;

        static MouseDevice* get();
    };
}
