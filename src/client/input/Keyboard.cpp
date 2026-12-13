#include "pch.h"
#include "Keyboard.h"
#include "client/event/events/CharEvent.h"
#include "mc/common/client/input/ClientInputHandler.h"
#include <client/script/PluginManager.h>
#include <chrono>
#include <client/Latite.h>

Keyboard::Keyboard() {
    Eventing::get().listen<KeyUpdateEvent>(this, (EventListenerFunc)&Keyboard::onKey, 4);
}

// TODO: better method
void Keyboard::findTextInput() {
    bool backspaceHeld = keyMapAdjusted['\b'];
    static std::chrono::high_resolution_clock::time_point backspaceStart = std::chrono::high_resolution_clock::now();
    if (!backspaceHeld) {
        backspaceStart = std::chrono::high_resolution_clock::now();
    }
    auto timeNow = std::chrono::high_resolution_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(timeNow - backspaceStart).count();

    for (int i = 0; i < 256; i++) {
        winKeyMap[i] = static_cast<BYTE>(keyMapAdjusted[i]);
        if (i == VK_SHIFT) {
            winKeyMap[i] = keyMapAdjusted[i] ? 0x80 : 0x0;
        }
        int caps = GetKeyState(VK_CAPITAL);
        winKeyMap[VK_CAPITAL] = caps;

        bool isDown = keyMapAdjusted[i];
        bool oldIsDown = keyMapOld[i];

        if (isDown && !oldIsDown && i != VK_ESCAPE) {
            if (keyMapAdjusted[VK_RETURN]) {
                onChar((char)2, false);
            }
            if (keyMapAdjusted[VK_CONTROL]) {
                if (i == 'V') {
                    std::wstring str = util::GetClipboardText();
                    for (wchar_t ch : str) {
                        onChar(ch);
                    }
                } else if (i == 'C') {
                    onChar((wchar_t)1, false);
                } else if (i == 'A') {
                    onChar(wchar_t(3), false);
                }
            } else {
                uint64_t dwChars = 0;
                DWORD dwScanCode = 0;
                (reinterpret_cast<WORD*>(&dwScanCode))[1] = keyMapAdjusted[i];
                int res = ToUnicode(i, dwScanCode, winKeyMap, (LPWSTR)&dwChars, 4, 0);
                if (res > 0) {
                    wchar_t* chars = reinterpret_cast<wchar_t*>(&dwChars);
                    onChar(chars[0]);

                    if (res == 2) { // If there's an extra character
                        onChar(chars[1]);
                    }
                }
            }
        }
    }

    if (ms > 350) {
        onChar('\b');
    }

    memcpy(keyMapOld, keyMapAdjusted, 0x100 * sizeof(int));
}

bool Keyboard::isKeyDown(int vKey) {
    if (controller_input::isButton(vKey)) {
        return controllerButtonMap[vKey - controller_input::KEY_BASE];
    }
    if (vKey < 0 || vKey >= 0x100) return false;
    return keyMapAdjusted[vKey];
}

int Keyboard::getMappedKey(std::string const& name) {
    if (Latite::get().gameVersion == "1.26.70") {
        // ClientInstance::inputHandler is intentionally unavailable on 1.26.70.3 until its
        // new layout/mapping offsets are verified. Preserve the standard Bedrock defaults for
        // the built-in modules that only need their common movement and UI bindings.
        if (name == "forward") return 'W';
        if (name == "left") return 'A';
        if (name == "back") return 'S';
        if (name == "right") return 'D';
        if (name == "jump" || name == "space") return VK_SPACE;
        if (name == "sneak") return VK_SHIFT;
        if (name == "sprint") return VK_CONTROL;
        if (name == "inventory") return 'E';
        if (name == "drop") return 'Q';
        if (name == "chat") return 'T';
        if (name == "command") return VK_OEM_2;
        if (name == "pause") return VK_ESCAPE;
        if (name == "pickItem") return VK_MBUTTON;
        if (name == "attack") return VK_LBUTTON;
        if (name == "use") return VK_RBUTTON;
        if (name == "togglePerspective") return VK_F5;
        if (name == "toggleHud") return VK_F1;
        return 0;
    }

    auto* client = SDK::ClientInstance::get();
    auto* inputHandler = client ? client->inputHandler : nullptr;
    auto* mappingFactory = inputHandler ? inputHandler->mappingFactory : nullptr;
    auto* keyboardLayout = mappingFactory ? mappingFactory->defaultKeyboardLayout : nullptr;
    return keyboardLayout ? keyboardLayout->findValue(name) : 0;
}

void Keyboard::setControllerButtonState(int key, bool isDown) {
    if (!controller_input::isButton(key)) return;
    controllerButtonMap[key - controller_input::KEY_BASE] = isDown;
}

void Keyboard::onChar(wchar_t ch, bool isChar) {
    bool cancel = false;
    if (isChar) {
        PluginManager::Event::Value val { L"characters" };
        val.val = std::wstring(1, ch);
        PluginManager::Event sEv { L"text-input", { val }, true };
        cancel = Latite::getPluginManager().dispatchEvent(sEv);
    }

    if (!cancel) {
        CharEvent ev { ch, isChar };
        Eventing::get().dispatch(ev);
    }
}

void Keyboard::onKey(Event& evGeneric) {
    auto& ev = reinterpret_cast<KeyUpdateEvent&>(evGeneric);
    if (controller_input::isButton(ev.getKey())) {
        setControllerButtonState(ev.getKey(), ev.isDown());
        return;
    }
    if (ev.getKey() < 0 || ev.getKey() >= 0x100) return;
    this->keyMapAdjusted[ev.getKey()] = ev.isDown();
}
