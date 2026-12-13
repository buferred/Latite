#include "pch.h"
#include "Hitboxes.h"
#include <util/DrawUtil3D.h>
#include <mc/common/client/renderer/MaterialPtr.h>
#include <mc/common/world/level/Level.h>
#include "client/event/events/RenderLevelEvent.h"
#include "client/event/events/TickEvent.h"

Hitboxes::Hitboxes()
    : Module("Hitboxes", LocalizeString::get("client.module.hitboxes.name"),
             LocalizeString::get("client.module.hitboxes.desc"), GAME) {
    addSetting("transparent", LocalizeString::get("client.module.hitboxes.transparent.name"),
               LocalizeString::get("client.module.hitboxes.transparent.desc"), transparent);
    addSetting("boxColor", LocalizeString::get("client.module.hitboxes.boxColor.name"),
               LocalizeString::get("client.module.hitboxes.boxColor.desc"), boxColor);
    addSetting("showEyeLine", LocalizeString::get("client.module.hitboxes.showEyeLine.name"),
               LocalizeString::get("client.module.hitboxes.showEyeLine.desc"), this->showEyeLine);
    addSetting("eyeLine", LocalizeString::get("client.module.hitboxes.eyeLine.name"),
               LocalizeString::get("client.module.hitboxes.eyeLine.desc"), this->eyeColor, "showEyeLine"_istrue);
    addSetting("showLookingAt", LocalizeString::get("client.module.hitboxes.showLookingAt.name"),
               LocalizeString::get("client.module.hitboxes.showLookingAt.desc"), this->showLine);
    addSetting("lookingAt", LocalizeString::get("client.module.hitboxes.lookingAt.name"),
               LocalizeString::get("client.module.hitboxes.lookingAt.desc"), this->lineColor, "showLookingAt"_istrue);
    addSetting("items", LocalizeString::get("client.module.hitboxes.items.name"),
               LocalizeString::get("client.module.hitboxes.items.desc"), items);

    Eventing::get().listen<TickEvent, &Hitboxes::onTick>(this);
    Eventing::get().listen<RenderLevelEvent, &Hitboxes::onRenderLevel>(this);
}

void Hitboxes::onTick(TickEvent& event) {
    currentLevel = event.getLevel();
}

void Hitboxes::onRenderLevel(RenderLevelEvent& event) {
    auto* client = SDK::ClientInstance::get();
    auto* localPlayer = client ? client->getLocalPlayer() : nullptr;
    auto* levelRenderer = event.getLevelRenderer();
    auto* screenContext = event.getScreenContext();
    auto* level = currentLevel;

    if (!localPlayer || !level || !levelRenderer || !screenContext) return;

    auto* material = SDK::MaterialPtr::getSelectionOverlayMaterial();
    if (!std::get<BoolValue>(transparent)) {
        material = SDK::MaterialPtr::getSelectionBoxMaterial();
    }
    MCDrawUtil3D dc { levelRenderer, screenContext, material };

    const auto boxColorValue = std::get<ColorValue>(boxColor).getMainColor();
    const auto lineColorValue = std::get<ColorValue>(lineColor).getMainColor();
    const auto eyeColorValue = std::get<ColorValue>(eyeColor).getMainColor();
    const bool showEyes = std::get<BoolValue>(showEyeLine);
    const bool showLookingDirection = std::get<BoolValue>(showLine);
    const bool showItems = std::get<BoolValue>(items);

    for (auto* actor : level->getRuntimeActorList()) {
        if (!actor || actor->isInvisible() || actor == localPlayer) continue;
        if (!showItems && actor->getEntityTypeID() == 64) continue;

        // The old interpolation read ClientInstance::minecraft->timer, which is not a
        // verified 1.26.70.3 member. Render the actor's current ECS-backed position instead.
        const Vec3 position = actor->getPos();
        AABB bounds = actor->getBoundingBox();
        const float eyeOffset = position.y - bounds.lower.y;
        const Vec3 rebasePosition { position.x, position.y - eyeOffset + (bounds.higher.y - bounds.lower.y) / 2.f,
                                    position.z };
        bounds.rebase(rebasePosition);

        dc.drawBox(bounds, boxColorValue);

        float eyeLineY = position.y;
        const bool customEyeLine = LatiteMath::aequals(bounds.lower.y, position.y);
        if (customEyeLine) {
            eyeLineY = bounds.lower.y + (bounds.higher.y - bounds.lower.y) * 0.85f;
        }

        if (showEyes) {
            const Vec3 topLeft { bounds.lower.x, eyeLineY, bounds.lower.z };
            const Vec3 topRight { bounds.higher.x, eyeLineY, bounds.lower.z };
            const Vec3 bottomRight { bounds.higher.x, eyeLineY, bounds.higher.z };
            const Vec3 bottomLeft { bounds.lower.x, eyeLineY, bounds.higher.z };
            dc.drawQuad(topLeft, topRight, bottomRight, bottomLeft, eyeColorValue);
        }

        if (showLookingDirection) {
            const float yaw = (actor->getRot().y + 90.f) * (pi_f / 180.f);
            const float pitch = actor->getRot().x * -(pi_f / 180.f);
            Vec3 direction {
                cos(yaw) * cos(pitch),
                sin(pitch),
                sin(yaw) * cos(pitch),
            };

            Vec3 start = position;
            start.y = customEyeLine ? eyeLineY : position.y;
            dc.drawLine(start, start + direction, lineColorValue);
        }
    }

    dc.flush();
}
