#include "pch.h"
#include "ToggleSprintSneak.h"
#include "client/Latite.h"
#include "client/input/Keyboard.h"
#include "client/event/events/TickEvent.h"

ToggleSprintSneak::ToggleSprintSneak()
    : TextModule("ToggleSprintSneak", LocalizeString::get("client.textmodule.toggleSprintSneak.name"),
                 LocalizeString::get("client.textmodule.toggleSprintSneak.desc"), GAMEHUD, 400.f, 0, true) {
    listen<TickEvent>(static_cast<EventListenerFunc>(&ToggleSprintSneak::onTick));

    addSetting("label", LocalizeString::get("client.textmodule.toggleSprintSneak.label.name"),
               LocalizeString::get("client.textmodule.toggleSprintSneak.label.desc"), label);
    addSetting("toggleSprint", LocalizeString::get("client.textmodule.toggleSprintSneak.toggleSprint.name"),
               LocalizeString::get("client.textmodule.toggleSprintSneak.toggleSprint.desc"), sprint);
    addSetting("alwaysSprint", LocalizeString::get("client.textmodule.toggleSprintSneak.alwaysSprint.name"),
               LocalizeString::get("client.textmodule.toggleSprintSneak.alwaysSprint.desc"), alwaysSprint,
               "toggleSprint"_istrue);

    // sprintMode.addEntry({ sprint_mode_normal, "Normal", "Lets the game handle the sprinting" });
    // sprintMode.addEntry({ sprint_mode_raw, "Raw", "Latite makes the player sprint" });
    // addEnumSetting("sprintMode", "Sprint Mode", "The method used by the client to sprint", sprintMode,
    // "toggleSprint"_istrue);
    addSetting("toggleSneak", LocalizeString::get("client.textmodule.toggleSprintSneak.toggleSneak.name"),
               LocalizeString::get("client.textmodule.toggleSprintSneak.toggleSneak.desc"), sneak);
}

void ToggleSprintSneak::onTick(Event&) {
    auto* client = SDK::ClientInstance::get();
    auto* player = client ? client->getLocalPlayer() : nullptr;
    auto* input = player ? player->getMoveInputComponent() : nullptr;
    if (!input) return;

    auto& keyboard = Latite::getKeyboard();
    const int sprintKey = keyboard.getMappedKey("sprint");
    const int sneakKey = keyboard.getMappedKey("sneak");
    realSprint = sprintKey > 0 && keyboard.isKeyDown(sprintKey);
    realSneaking = sneakKey > 0 && keyboard.isKeyDown(sneakKey);

    if (realSprint && !lastSprintKey) {
        toggleSprinting = !toggleSprinting;
    }

    if (realSneaking && !lastSneakKey) {
        toggleSneaking = !toggleSneaking;
    }

    if (std::get<BoolValue>(sprint) && std::get<BoolValue>(alwaysSprint)) {
        toggleSprinting = true;
    }

    if (std::get<BoolValue>(sneak) && toggleSneaking) {
        input->rawInputState.sneakDown = true;
        left = L"Sneaking";
        right = L"Toggled";
    } else if ((std::get<BoolValue>(sprint) && toggleSprinting) || realSprint) {
        input->rawInputState.sprintDown = true;
        left = L"Sprinting";
        if (toggleSprinting) {
            right = std::get<BoolValue>(alwaysSprint) ? L"Always" : L"Toggled";
        }
        if (realSprint) right = L"Key Held";
    } else {
        left = L"Sprinting";
        right = L"Off";
    }

    lastSprintKey = realSprint;
    lastSneakKey = realSneaking;
}

std::wstringstream ToggleSprintSneak::text(bool isDefault, bool inEditor) {
    std::wstringstream wss;
    wss << left << " (" << right << ")";
    return wss;
}

bool ToggleSprintSneak::isActive() {
    return std::get<BoolValue>(this->label);
}
