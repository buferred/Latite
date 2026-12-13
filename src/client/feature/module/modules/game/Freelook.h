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
    Vec2 lockedPlayerRotation {};
    float lockedHeadYaw = 0.f;
    float lockedBodyYaw = 0.f;
    bool initialized = false;
    bool shouldHoldToToggle() override { return true; }
};
