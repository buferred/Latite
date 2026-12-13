#include "pch.h"
#include "MovableScoreboard.h"

#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>

MovableScoreboard::MovableScoreboard()
    : HUDModule("MovableScoreboard", LocalizeString::get("client.module.movableScoreboard.name"),
                LocalizeString::get("client.module.movableScoreboard.desc"), HUD, 0, false) {
    listen<RenderLayerEvent>((EventListenerFunc)&MovableScoreboard::onRenderLayer, true,
                             10 /*need to overpower the hud renderer*/);
}

void MovableScoreboard::render(DrawUtil& ctx, bool isDefault, bool inEditor) {
}

void MovableScoreboard::onRenderLayer(Event& evG) {
    auto& ev = reinterpret_cast<RenderLayerEvent&>(evG);
    auto* view = ev.getScreenView();
    if (!view || !view->visualTree || !view->visualTree->rootControl) {
        sidebar = nullptr;
        return;
    }

    auto* root = view->visualTree->rootControl;
    if (root->name != "hud_screen") {
        sidebar = nullptr;
        return;
    }

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* guiData = client ? client->getGuiData() : nullptr;
    if (!player || !guiData || guiData->guiScale <= 0.f) {
        sidebar = nullptr;
        return;
    }

    if (!isActive() || !isEnabled()) return;

    sidebar = root->findFirstDescendantWithName("sidebar");
    if (!sidebar) {
        rect.right = rect.left + 30.f;
        rect.bottom = rect.top + 30.f;
        return;
    }

    sidebar->position = { rect.left / guiData->guiScale, rect.top / guiData->guiScale };
    rect.right = rect.left + sidebar->bounds.x * guiData->guiScale;
    rect.bottom = rect.top + sidebar->bounds.y * guiData->guiScale;
    updatePos();
}

void MovableScoreboard::updatePos() {
    if (!sidebar) return;
    sidebar->getDescendants([](std::shared_ptr<SDK::UIControl> control) {
        if (control) control->updatePos();
    });
}
