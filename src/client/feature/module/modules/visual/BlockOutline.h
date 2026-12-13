#pragma once

class TickEvent;
class RenderLevelEvent;

#include "../../Module.h"
#include "util/LMath.h"
#include <cstdint>
#include <optional>

namespace SDK {
    class Level;
}

class BlockOutline : public Module {
public:
    BlockOutline();

    void onOutlineSelection(Event& evG);
    void onTick(TickEvent& event);
    void onRenderLevel(RenderLevelEvent& event);

private:
    ValueType renderThrough = BoolValue(false);
    ValueType transparent = BoolValue(true);
    ValueType outlineVanilla = BoolValue(false);

    ValueType outline = BoolValue(true);
    ValueType outlineColor = ColorValue(0.f, 0.f, 0.f);

    ValueType overlay = BoolValue(false);
    ValueType faceOverlay = BoolValue(false);
    ValueType overlayColor = ColorValue(1.f, 1.f, 1.f, 0.5f);

    SDK::Level* currentLevel = nullptr;
    std::optional<AABB> pendingBlockBox;
    int8_t pendingFace = -1;
};
