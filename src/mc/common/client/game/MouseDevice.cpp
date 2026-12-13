#include "MouseDevice.h"
#include <atomic>

namespace {
    std::atomic<float> cursorPositionX { 0.f };
    std::atomic<float> cursorPositionY { 0.f };
}

Vec2 SDK::MouseDevice::getCursorPosition() noexcept {
    return { cursorPositionX.load(std::memory_order_relaxed), cursorPositionY.load(std::memory_order_relaxed) };
}

void SDK::MouseDevice::updateCursorPosition(float x, float y) noexcept {
    cursorPositionX.store(x, std::memory_order_relaxed);
    cursorPositionY.store(y, std::memory_order_relaxed);
}

SDK::MouseDevice* SDK::MouseDevice::get() {
    static auto mouse = reinterpret_cast<MouseDevice*>(Signatures::Misc::mouseDevice.result);
    return mouse;
}
