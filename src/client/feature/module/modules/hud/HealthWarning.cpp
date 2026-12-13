#include "HealthWarning.h"
#include "client/event/events/RenderLayerEvent.h"
#include "mc/common/client/game/FontRepository.h"
#include "mc/common/client/gui/controls/UIControl.h"
#include "mc/common/client/gui/controls/VisualTree.h"
#include "pch.h"
#include "util/WorldToScreen.h"

HealthWarning::HealthWarning()
    : Module("HealthWarning", LocalizeString::get("client.hudmodule.healthWarning.name"),
             LocalizeString::get("client.hudmodule.healthWarning.desc"), HUD, nokeybind) {
    this->listen<RenderLayerEvent>(&HealthWarning::onRenderLayer);
    addSetting("vignetteColor", LocalizeString::get("client.hudmodule.healthWarning.vignetteColor.name"), L"",
               vignetteColor);
    addSliderSetting("healthPointThreshold",
                     LocalizeString::get("client.hudmodule.healthWarning.healthPointThreshold.name"), L"",
                     healthPointThreshold, FloatValue(1.f), FloatValue(19.f), FloatValue(.5f));
    addSliderSetting("vignetteFade", LocalizeString::get("client.hudmodule.healthWarning.vignetteFade.name"), L"",
                     vignetteFade, FloatValue(0.f), FloatValue(1.f), FloatValue(.1f));
}

void HealthWarning::onRenderLayer(Event& evG) {
    RenderLayerEvent& ev = reinterpret_cast<RenderLayerEvent&>(evG);
    auto* screenView = ev.getScreenView();
    if (!screenView || !screenView->visualTree || !screenView->visualTree->rootControl) return;

    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* game = client ? client->minecraftGame : nullptr;
    auto* context = ev.getUIRenderContext();
    const bool canRender = player && game && context &&
                           screenView->visualTree->rootControl->name == "hud_screen";
    if (!canRender) return;

    auto* fontRepository = game->getFontRepository();
    auto* font = fontRepository ? fontRepository->getMinecraftFont() : nullptr;
    if (!font) return;

    StoredColor vignette = std::get<ColorValue>(vignetteColor).getMainColor();
    MCDrawUtil dc { context, font };

    if (std::get<FloatValue>(healthPointThreshold) > player->getHealth().value_or(20.f)) {
        dc.drawVignette({ vignette.r, vignette.g, vignette.b, vignette.a }, std::get<FloatValue>(vignetteFade));
    }
}
