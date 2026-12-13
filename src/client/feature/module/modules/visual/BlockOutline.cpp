#include "pch.h"
#include "BlockOutline.h"
#include <util/DrawUtil3D.h>
#include <mc/common/client/renderer/MaterialPtr.h>
#include <mc/common/world/level/HitResult.h>
#include <mc/common/world/level/Level.h>
#include "client/event/events/RenderLevelEvent.h"
#include "client/event/events/TickEvent.h"

BlockOutline::BlockOutline()
    : Module("BlockOutline", LocalizeString::get("client.module.blockOutline.name"),
             LocalizeString::get("client.module.blockOutline.desc"), GAME) {
    addSetting("renderThrough", LocalizeString::get("client.module.blockOutline.renderThrough.name"),
               LocalizeString::get("client.module.blockOutline.renderThrough.desc"), this->renderThrough);
    addSetting("transparent", LocalizeString::get("client.module.blockOutline.transparent.name"),
               LocalizeString::get("client.module.blockOutline.transparent.desc"), this->transparent,
               "renderThrough"_isfalse);

    addSetting("vanillaOutline", LocalizeString::get("client.module.blockOutline.vanillaOutline.name"),
               LocalizeString::get("client.module.blockOutline.vanillaOutline.desc"), this->outlineVanilla);
    addSetting("outline", LocalizeString::get("client.module.blockOutline.outline.name"),
               LocalizeString::get("client.module.blockOutline.outline.desc"), this->outline, "vanillaOutline"_isfalse);
    addSetting("outlineColor", LocalizeString::get("client.module.blockOutline.outlineColor.name"),
               LocalizeString::get("client.module.blockOutline.outlineColor.desc"), this->outlineColor, "outline");

    addSetting("overlay", LocalizeString::get("client.module.blockOutline.overlay.name"),
               LocalizeString::get("client.module.blockOutline.overlay.desc"), this->overlay);
    addSetting("faceOverlay", LocalizeString::get("client.module.blockOutline.faceOverlay.name"),
               LocalizeString::get("client.module.blockOutline.faceOverlay.desc"), this->faceOverlay);
    addSetting("overlayColor", LocalizeString::get("client.module.blockOutline.overlayColor.name"),
               LocalizeString::get("client.module.blockOutline.overlayColor.desc"), this->overlayColor, "overlay");

    listen<OutlineSelectionEvent>((EventListenerFunc)&BlockOutline::onOutlineSelection, false, 1);
    Eventing::get().listen<TickEvent, &BlockOutline::onTick>(this);
    Eventing::get().listen<RenderLevelEvent, &BlockOutline::onRenderLevel>(this);
}

void BlockOutline::onTick(TickEvent& event) {
    currentLevel = event.getLevel();
}

void BlockOutline::onOutlineSelection(Event& evG) {
    auto& ev = reinterpret_cast<OutlineSelectionEvent&>(evG);
    if (!std::get<BoolValue>(outlineVanilla)) ev.setCancelled();

    // Capture the selection during the block-outline hook. Drawing is deferred until the
    // level-render event, which supplies the renderer and screen context for this frame.
    pendingBlockBox = ev.getBoundingBox();
    pendingFace = -1;

    if (currentLevel) {
        if (auto* hitResult = currentLevel->getHitResult();
            hitResult && hitResult->hitType == SDK::HitType::BLOCK) {
            pendingFace = hitResult->face;
        }
    }
}

void BlockOutline::onRenderLevel(RenderLevelEvent& event) {
    if (!pendingBlockBox) return;

    const AABB blockBox = *pendingBlockBox;
    pendingBlockBox.reset();

    auto* levelRenderer = event.getLevelRenderer();
    auto* screenContext = event.getScreenContext();
    if (!levelRenderer || !screenContext) return;

    auto* material =
        std::get<BoolValue>(renderThrough)
            ? SDK::MaterialPtr::getUIColor()
            : (std::get<BoolValue>(transparent) ? SDK::MaterialPtr::getSelectionOverlayMaterial()
                                                : SDK::MaterialPtr::getSelectionBoxMaterial());
    MCDrawUtil3D dc { levelRenderer, screenContext, material };

    if (std::get<BoolValue>(outline)) {
        dc.drawBox(blockBox, std::get<ColorValue>(outlineColor).getMainColor());
    }

    if (std::get<BoolValue>(overlay)) {
        const Vec3 lo = blockBox.lower;
        const Vec3 hi = blockBox.higher;
        const auto color = std::get<ColorValue>(overlayColor).getMainColor();

        auto drawUp = [&]() {
            dc.fillQuad({ lo.x, hi.y, lo.z }, { hi.x, hi.y, lo.z }, { hi.x, hi.y, hi.z }, { lo.x, hi.y, hi.z }, color);
        };
        auto drawDown = [&]() {
            dc.fillQuad({ lo.x, lo.y, lo.z }, { hi.x, lo.y, lo.z }, { hi.x, lo.y, hi.z }, { lo.x, lo.y, hi.z }, color);
        };
        auto drawEast = [&]() {
            dc.fillQuad({ hi.x, lo.y, lo.z }, { hi.x, hi.y, lo.z }, { hi.x, hi.y, hi.z }, { hi.x, lo.y, hi.z }, color);
        };
        auto drawWest = [&]() {
            dc.fillQuad({ lo.x, lo.y, lo.z }, { lo.x, hi.y, lo.z }, { lo.x, hi.y, hi.z }, { lo.x, lo.y, hi.z }, color);
        };
        auto drawSouth = [&]() {
            dc.fillQuad({ lo.x, lo.y, hi.z }, { lo.x, hi.y, hi.z }, { hi.x, hi.y, hi.z }, { hi.x, lo.y, hi.z }, color);
        };
        auto drawNorth = [&]() {
            dc.fillQuad({ lo.x, lo.y, lo.z }, { lo.x, hi.y, lo.z }, { hi.x, hi.y, lo.z }, { hi.x, lo.y, lo.z }, color);
        };

        // HitResult face values match Bedrock's DOWN/UP/NORTH/SOUTH/WEST/EAST ordering.
        if (std::get<BoolValue>(faceOverlay) && pendingFace >= 0) {
            switch (pendingFace) {
            case 0: drawDown(); break;
            case 1: drawUp(); break;
            case 2: drawNorth(); break;
            case 3: drawSouth(); break;
            case 4: drawWest(); break;
            case 5: drawEast(); break;
            default:
                drawNorth(); drawEast(); drawSouth(); drawWest(); drawUp(); drawDown();
                break;
            }
        } else {
            drawNorth();
            drawEast();
            drawSouth();
            drawWest();
            drawUp();
            drawDown();
        }
    }

    dc.flush();
}
