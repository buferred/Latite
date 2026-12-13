#pragma once

#include <cstddef>
#include <cstdint>

namespace SDK {
    struct MouseAction {
        int16_t x;
        int16_t y;
        int16_t dx;
        int16_t dy;
        int8_t action;
        int8_t data;
        int pointerId;
        bool forceMotionlessPointer;
    };

    // Minecraft 1.26.70.3 processes MouseAction entries with a 0x14-byte stride.
    static_assert(sizeof(MouseAction) == 0x14);
    static_assert(offsetof(MouseAction, action) == 0x08);
    static_assert(offsetof(MouseAction, data) == 0x09);
    static_assert(offsetof(MouseAction, pointerId) == 0x0C);
    static_assert(offsetof(MouseAction, forceMotionlessPointer) == 0x10);
}
