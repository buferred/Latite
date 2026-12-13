#include "pch.h"
#include "MovableCoordinates.h"
#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>

MovableCoordinates::MovableCoordinates()
    : HUDModule("MovableCoordinates", LocalizeString::get("client.hudmodule.movableCoordinates.name"),
                LocalizeString::get("client.hudmodule.movableCoordinates.desc"), HUD, 0, false) {
    listen<RenderLayerEvent>(static_cast<EventListenerFunc>(&MovableCoordinates::onRenderLayer), true,
                             10 /*need to overpower the hud renderer*/);
    addSetting("hideVanillaCoordinates",
               LocalizeString::get("client.hudmodule.movableCoordinates.hideVanillaCoordinates.name"), L"",
               this->hideVanillaCoordinates);
}

void MovableCoordinates::render(DrawUtil& ctx, bool isDefault, bool inEditor) {
}

void MovableCoordinates::onRenderLayer(Event& evG) {
    auto& ev = reinterpret_cast<RenderLayerEvent&>(evG);
    auto* view = ev.getScreenView();
    if (!view || !view->visualTree || !view->visualTree->rootControl) {
        vanillaCoordinates = nullptr;
        return;
    }

    auto* root = view->visualTree->rootControl;
    if (root->name != "hud_screen") {
        // ScreenViews own their UI controls. Never keep a pointer from an old tree across
        // a screen transition; the next HUD tree will provide a fresh player_position.
        vanillaCoordinates = nullptr;
        return;
    }

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* guiData = client ? client->getGuiData() : nullptr;
    if (!player || !guiData || guiData->guiScale <= 0.f) {
        vanillaCoordinates = nullptr;
        return;
    }

    if (isActive() && isEnabled()) {
        vanillaCoordinates = root->findFirstDescendantWithName("player_position");
        if (!vanillaCoordinates) return;

        if (std::get<BoolValue>(hideVanillaCoordinates)) {
            vanillaCoordinates->position = { 9999.f, 9999.f };
        } else {
            vanillaCoordinates->position = { rect.left / guiData->guiScale, rect.top / guiData->guiScale };
            rect.right = rect.left + vanillaCoordinates->bounds.x * guiData->guiScale;
            rect.bottom = rect.top + vanillaCoordinates->bounds.y * guiData->guiScale;
        }
        updatePos();
    } else if (!isEnabled() && vanillaCoordinates) {
        vanillaCoordinates->position = { 3.f, 52.f };
        updatePos();
        vanillaCoordinates = nullptr;
    }
}

void MovableCoordinates::updatePos() {
    if (!vanillaCoordinates) return;
    vanillaCoordinates->getDescendants([](std::shared_ptr<SDK::UIControl> control) {
        if (control) control->updatePos();
    });
}
