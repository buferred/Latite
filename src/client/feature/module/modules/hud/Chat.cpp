#include "pch.h"
#include "Chat.h"

#include <algorithm>
#include <cmath>

#include <mc/common/client/gui/ScreenView.h>
#include <mc/common/client/gui/controls/VisualTree.h>
#include <mc/common/client/gui/controls/UIControl.h>

Chat::Chat()
    : HUDModule("Chat", L"Chat", L"A movable custom chat overlay.", HUD) {
    listen<ChatMessageEvent>(static_cast<EventListenerFunc>(&Chat::onText));
    listen<RenderLayerEvent>(static_cast<EventListenerFunc>(&Chat::onRenderLayer), true, 10);

    addSliderSetting("chatWidth", L"Chat Width", L"", chatWidth, FloatValue(160.f), FloatValue(900.f),
                     FloatValue(10.f));
    addSetting("backgroundColor", L"Background Color", L"Background behind chat messages.", backgroundColor);
    addSetting("textColor", L"Text Color", L"Chat message text color.", textColor);
    addSetting("antiSpam", L"Anti Spam", L"Combine repeated messages into a single counter.", antiSpam);
    addSliderSetting("animSpeed", L"Fade Time", L"Message fade-in and fade-out duration.", animationSpeed,
                     FloatValue(0.f), FloatValue(2.f), FloatValue(0.05f));
    addSliderSetting("messageDuration", L"Message Duration", L"How long each message stays visible.", messageDuration,
                     FloatValue(1.f), FloatValue(60.f), FloatValue(1.f));
    addSliderSetting("textSize", L"Text Size", L"Chat message font size.", textSize, FloatValue(10.f), FloatValue(32.f),
                     FloatValue(1.f));

    // Keep vanilla chat insertion untouched. Its visual panel is hidden only while this
    // module is active, and restored using its original position when disabled.
    setEnabled(true);
    showPreview = true;
}

void Chat::render(DrawUtil& ctx, bool, bool inEditor) {
    const float windowWidth = std::clamp(std::get<FloatValue>(chatWidth).value, 160.f, 900.f);
    const float fontSize = std::clamp(std::get<FloatValue>(textSize).value, 10.f, 32.f);
    const float rowHeight = std::max(fontSize * 1.45f, 22.f);
    const float windowHeight = rowHeight * static_cast<float>(maxVisibleMessages);

    const auto duration = std::chrono::milliseconds(
        static_cast<int64_t>(std::clamp(std::get<FloatValue>(messageDuration).value, 1.f, 60.f) * 1000.f));
    const auto fadeDuration = std::chrono::milliseconds(
        static_cast<int64_t>(std::clamp(std::get<FloatValue>(animationSpeed).value, 0.f, 2.f) * 1000.f));
    const auto now = std::chrono::system_clock::now();

    const d2d::Color background = std::get<ColorValue>(backgroundColor).getMainColor();
    const d2d::Color foreground = std::get<ColorValue>(textColor).getMainColor();
    const float maxTextWidth = std::max(1.f, windowWidth - 12.f);

    std::lock_guard lock(messagesMutex);

    // Newest messages are stored first, so expired entries can only be removed from the back.
    while (!messages.empty() && now - messages.back().timeCreated >= duration + fadeDuration) {
        messages.pop_back();
    }

    auto drawLine = [&](std::wstring text, float alpha, std::size_t duplicateCount, float y) {
        if (duplicateCount > 1) {
            text += L" [" + std::to_wstring(duplicateCount) + L"]";
        }

        // Keep entries to one measured line so long server messages cannot make the hitbox
        // and layout fluctuate unpredictably between renderer backends.
        if (ctx.getTextSize(text, Renderer::FontSelection::PrimaryRegular, fontSize).x > maxTextWidth) {
            const std::wstring ellipsis = L"...";
            while (!text.empty() &&
                   ctx.getTextSize(text + ellipsis, Renderer::FontSelection::PrimaryRegular, fontSize).x >
                       maxTextWidth) {
                text.pop_back();
            }
            text += ellipsis;
        }

        const d2d::Rect rowRect { 0.f, y, windowWidth, y + rowHeight };
        const d2d::Rect textRect { 6.f, y + 2.f, windowWidth - 6.f, y + rowHeight - 2.f };
        ctx.fillRectangle(rowRect, background.asAlpha(background.a * alpha));
        ctx.drawText(textRect, text, foreground.asAlpha(foreground.a * alpha), Renderer::FontSelection::PrimaryRegular,
                     fontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
    };

    float y = windowHeight - rowHeight;
    std::size_t rendered = 0;
    for (const auto& message : messages) {
        if (rendered >= maxVisibleMessages) break;

        const auto age = std::chrono::duration_cast<std::chrono::milliseconds>(now - message.timeCreated);
        float alpha = 1.f;
        if (fadeDuration.count() > 0) {
            if (age < fadeDuration) {
                const float fadeProgress = static_cast<float>(age.count()) / static_cast<float>(fadeDuration.count());
                alpha = std::clamp(fadeProgress, 0.f, 1.f);
            } else if (age > duration) {
                const auto remaining = duration + fadeDuration - age;
                alpha = std::clamp(static_cast<float>(remaining.count()) / static_cast<float>(fadeDuration.count()),
                                   0.f, 1.f);
            }
        }

        drawLine(util::StrToWStr(message.content), alpha, message.duplicate, y);
        y -= rowHeight;
        ++rendered;
    }

    if (inEditor && rendered == 0) {
        drawLine(L"Chat preview - send a message to populate", 0.75f, 1, windowHeight - rowHeight);
        rendered = 1;
    }

    rect.right = rect.left + windowWidth;
    rect.bottom = rect.top + (rendered == 0 ? 1.f : windowHeight);
}

void Chat::onText(Event& evGeneric) {
    auto& ev = reinterpret_cast<ChatMessageEvent&>(evGeneric);
    // Keep the game-owned chat insertion path intact. The custom overlay only copies messages;
    // it does not cancel the event or return a potentially invalid GuiMessage reference.
    addMessage(ev.getMessage());
}

void Chat::onRenderLayer(Event& evGeneric) {
    auto& ev = reinterpret_cast<RenderLayerEvent&>(evGeneric);
    auto* view = ev.getScreenView();
    if (!view || !view->visualTree || !view->visualTree->rootControl) return;

    auto* root = view->visualTree->rootControl;
    if (root->name != "hud_screen") return;

    auto* chatPanel = root->findFirstDescendantWithName("chat_panel");
    if (!chatPanel) {
        hiddenChatPanel = nullptr;
        hiddenChatRoot = nullptr;
        originalChatX = 0.f;
        vanillaChatHidden = false;
        return;
    }

    if (chatPanel != hiddenChatPanel || root != hiddenChatRoot) {
        hiddenChatPanel = chatPanel;
        hiddenChatRoot = root;
        originalChatX = chatPanel->position.x;
        vanillaChatHidden = false;
    }

    const bool shouldHide = isEnabled();
    if (shouldHide == vanillaChatHidden) return;

    constexpr float hiddenOffset = 20000.f;
    chatPanel->position.x = shouldHide ? originalChatX + hiddenOffset : originalChatX;
    chatPanel->getDescendants([](std::shared_ptr<SDK::UIControl> control) {
        if (control) control->updatePos();
    });
    vanillaChatHidden = shouldHide;
}

void Chat::addMessage(std::string const& message) {
    if (message.empty()) return;

    // Bound per-message allocation and total stored message count.
    std::string safeMessage = message.substr(0, 2048);
    const auto now = std::chrono::system_clock::now();

    std::lock_guard lock(messagesMutex);
    if (std::get<BoolValue>(antiSpam)) {
        auto existing = std::find_if(messages.begin(), messages.end(), [&](const ChatMessage& item) {
            return item.content == safeMessage;
        });
        if (existing != messages.end()) {
            ChatMessage updated = std::move(*existing);
            messages.erase(existing);
            ++updated.duplicate;
            updated.timeCreated = now;
            messages.push_front(std::move(updated));
            return;
        }
    }

    messages.emplace_front(std::move(safeMessage));
    while (messages.size() > maxStoredMessages) {
        messages.pop_back();
    }
}
