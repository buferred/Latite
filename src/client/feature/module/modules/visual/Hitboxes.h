#pragma once

class TickEvent;
class RenderLevelEvent;

#include "../../Module.h"

namespace SDK {
    class Level;
}

class Hitboxes : public Module {
public:
    void onTick(TickEvent& event);
    void onRenderLevel(RenderLevelEvent& event);

    Hitboxes();

private:
    EnumData mode;
    static constexpr int mode_bounding_box = 0;
    static constexpr int mode_hitbox = 1;

    ValueType transparent = BoolValue(false);
    ValueType boxColor = ColorValue(1.f, 1.f, 1.f, 1.f);

    ValueType showEyeLine = BoolValue(true);
    ValueType eyeColor = ColorValue(1.f, 0.f, 0.f, 1.f);

    ValueType showLine = BoolValue(true);
    ValueType lineColor = ColorValue(0.f, 0.f, 1.f, 1.f);

    ValueType showHelper = BoolValue(false);
    ValueType helperLineColor = ColorValue(1.f, 0.f, 1.f, 1.f);

    ValueType localPlayer = BoolValue(true);
    ValueType items = BoolValue(true);

    SDK::Level* currentLevel = nullptr;
};
