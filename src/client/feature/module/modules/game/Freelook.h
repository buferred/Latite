#pragma once
#include <client/feature/module/Module.h>

class Freelook : public Module {
public:
    Freelook();
    ~Freelook() override = default;

    void onCameraUpdate(Event&);
    void onPerspective(Event&);
    void onTurnDelta(Event&);

    void onEnable() override;
    void onDisable() override;

private:
    Vec2 lastRot {};
    bool initialized = false;
    bool shouldHoldToToggle() override { return true; }
};
