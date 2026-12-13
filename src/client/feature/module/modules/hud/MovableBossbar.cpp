#include "pch.h"
#include "MovableBossbar.h"

#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>

MovableBossbar::MovableBossbar()
    : HUDModule("MovableBossbar", LocalizeString::get("client.hudmodule.movableBossbar.name"),
                LocalizeString::get("client.hudmodule.movableBossbar.desc"), HUD, 0, false) {
    listen<RenderLayerEvent>((EventListenerFunc)&MovableBossbar::onRenderLayer, true,
                             10 /*need to overpower the hud renderer*/);
    addSetting("hideBossbar", LocalizeString::get("client.hudmodule.movableBossbar.hideBossbar.name"), L"",
               this->hideBossbar);
}

void MovableBossbar::render(DrawUtil& ctx, bool isDefault, bool inEditor) {
}

void MovableBossbar::onRenderLayer(Event& evG) {
    auto& ev = reinterpret_cast<RenderLayerEvent&>(evG);
    auto* view = ev.getScreenView();
    if (!view || !view->visualTree || !view->visualTree->rootControl) {
        bossHealthGrid = nullptr;
        return;
    }

    auto* root = view->visualTree->rootControl;
    if (root->name != "hud_screen") {
        bossHealthGrid = nullptr;
        return;
    }

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* guiData = client ? client->getGuiData() : nullptr;
    if (!player || !guiData || guiData->guiScale <= 0.f) {
        bossHealthGrid = nullptr;
        return;
    }

    if (!isActive() || !isEnabled()) return;

    bossHealthGrid = root->findFirstDescendantWithName("boss_health_grid");
    if (!bossHealthGrid) {
        rect.right = rect.left + 100.f;
        rect.bottom = rect.top + 100.f;
        return;
    }

    if (std::get<BoolValue>(hideBossbar)) {
        bossHealthGrid->position = { 9999.f, 9999.f };
    } else {
        bossHealthGrid->position = { rect.left / guiData->guiScale, rect.top / guiData->guiScale };
        rect.right = rect.left + bossHealthGrid->bounds.x * guiData->guiScale;
        rect.bottom = rect.top + bossHealthGrid->bounds.y * guiData->guiScale;
    }
    updatePos();
}

void MovableBossbar::updatePos() {
    if (!bossHealthGrid) return;
    bossHealthGrid->getDescendants([](std::shared_ptr<SDK::UIControl> control) {
        if (control) control->updatePos();
    });
}
