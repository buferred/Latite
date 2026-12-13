#include "pch.h"
#include "Freelook.h"

#include <algorithm>
#include <cmath>

Freelook::Freelook()
    : Module("Freelook", LocalizeString::get("client.module.freelook.name"),
             LocalizeString::get("client.module.freelook.desc"), GAME, 'F') {
    listen<UpdatePlayerCameraEvent>(static_cast<EventListenerFunc>(&Freelook::onCameraUpdate));
    listen<PerspectiveEvent>(static_cast<EventListenerFunc>(&Freelook::onPerspective));
    listen<TurnDeltaEvent>(static_cast<EventListenerFunc>(&Freelook::onTurnDelta), false, -10);
}

void Freelook::onCameraUpdate(Event& evGeneric) {
    if (!initialized) return;

    auto& ev = reinterpret_cast<UpdatePlayerCameraEvent&>(evGeneric);
    ev.setViewAngles(lastRot);
}

void Freelook::onPerspective(Event& evGeneric) {
    if (!initialized) return;

    auto& ev = reinterpret_cast<PerspectiveEvent&>(evGeneric);
    ev.getView() = 1;
}

void Freelook::onTurnDelta(Event& evGeneric) {
    auto& ev = reinterpret_cast<TurnDeltaEvent&>(evGeneric);

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* actorRotation = player ? player->tryGetComponent<SDK::ActorRotationComponent>() : nullptr;
    if (!player || !actorRotation) return;

    // Configs can enable hold modules before a world exists. Initialize lazily on the
    // first actual player turn instead of dereferencing a menu-time player pointer.
    if (!initialized) {
        lastRot = actorRotation->rotation;
        initialized = true;
    }

    const Vec2 delta = ev.getDelta() * Vec2(ev.getSensitivity(), ev.getSensitivity());
    lastRot.x = std::clamp(lastRot.x + delta.x, -90.f, 90.f);
    lastRot.y = std::remainder(lastRot.y + delta.y, 360.f);

    // The camera is updated by hkUpdatePlayer from lastRot. Do not apply this input delta
    // to LocalPlayer::applyTurnDelta, otherwise the avatar's head/body rotate with the camera.
    ev.setDelta(Vec2 {});
}

void Freelook::onEnable() {
    initialized = false;

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* actorRotation = player ? player->tryGetComponent<SDK::ActorRotationComponent>() : nullptr;
    if (player && actorRotation) {
        lastRot = actorRotation->rotation;
        initialized = true;
    }
}

void Freelook::onDisable() {
    if (!initialized) return;

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    if (player) {
        // Commit the final freelook direction when the hold key is released. These
        // components are entity-owned; avoid the unverified Actor::rotation member offset.
        if (auto* actorRotation = player->tryGetComponent<SDK::ActorRotationComponent>()) {
            actorRotation->rotation = lastRot;
        }
        player->setYHeadRotations(lastRot.y, lastRot.y);
        player->setYBodyRotations(lastRot.y, lastRot.y);
    }

    initialized = false;
}
