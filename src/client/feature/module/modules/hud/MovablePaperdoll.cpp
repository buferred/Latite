#include "pch.h"
#include "MovablePaperdoll.h"
#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>
#include <mc/common/client/renderer/HudPlayerRenderer.h>

MovablePaperdoll::MovablePaperdoll()
    : HUDModule("Paperdoll", LocalizeString::get("client.hudmodule.movablePaperdoll.name"),
                LocalizeString::get("client.hudmodule.movablePaperdoll.desc"), HUD) {
    addSetting("alwaysShow", LocalizeString::get("client.hudmodule.movablePaperdoll.alwaysShow.name"),
               LocalizeString::get("client.hudmodule.movablePaperdoll.alwaysShow.desc"), alwaysShow);

    listen<RenderLayerEvent>(static_cast<EventListenerFunc>(&MovablePaperdoll::onRenderLayer), true,
                             10 /*need to overpower the hud renderer*/);
}

void MovablePaperdoll::render(DrawUtil& ctx, bool, bool) {
}

void MovablePaperdoll::onRenderLayer(Event& evG) {
    auto& ev = reinterpret_cast<RenderLayerEvent&>(evG);
    auto* view = ev.getScreenView();
    if (!view || !view->visualTree || !view->visualTree->rootControl) {
        hudPlayer = nullptr;
        return;
    }

    auto* root = view->visualTree->rootControl;
    if (root->name != "hud_screen") {
        hudPlayer = nullptr;
        return;
    }

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* guiData = client ? client->getGuiData() : nullptr;
    if (!player || !guiData || guiData->guiScale <= 0.f) {
        hudPlayer = nullptr;
        return;
    }

    if (!isActive() || !isEnabled()) return;

    hudPlayer = root->findFirstDescendantWithName("hud_player");
    if (!hudPlayer) {
        rect.right = rect.left + 15.f * guiData->guiScale;
        rect.bottom = rect.top + 30.f * guiData->guiScale;
        return;
    }

    hudPlayer->position = { rect.left / guiData->guiScale, rect.top / guiData->guiScale };
    hudPlayer->bounds = { getScale() * 15.f, getScale() * 15.f };
    rect.right = rect.left + 15.f * guiData->guiScale;
    rect.bottom = rect.top + 30.f * guiData->guiScale;

    if (std::get<BoolValue>(alwaysShow) && Latite::get().gameVersion != "1.26.70" &&
        hudPlayer->uiComponents.size() > 4) {
        auto* component = hudPlayer->uiComponents[4];
        if (component) {
            auto* customRender = reinterpret_cast<SDK::CustomRenderComponent*>(component);
            if (customRender->rend) customRender->rend->timeToClose = 1.f;
        }
    }
}
