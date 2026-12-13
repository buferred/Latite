#pragma once

#include <client/feature/module/HUDModule.h>
#include <deque>
#include <mutex>

namespace SDK {
    class UIControl;
}

class Chat : public HUDModule {
public:
    Chat();
    ~Chat() override = default;

    void render(DrawUtil& ctx, bool isDefault, bool inEditor) override;

private:
    void onText(Event& ev);
    void onRenderLayer(Event& ev);
    void addMessage(std::string const& message);

    struct ChatMessage {
        std::chrono::system_clock::time_point timeCreated;
        std::string content;
        std::size_t duplicate = 1;

        explicit ChatMessage(std::string text)
            : timeCreated(std::chrono::system_clock::now())
            , content(std::move(text)) {}
    };

    static constexpr std::size_t maxVisibleMessages = 10;
    static constexpr std::size_t maxStoredMessages = 100;

    std::mutex messagesMutex;
    std::deque<ChatMessage> messages;

    ValueType chatWidth = FloatValue(500.f);
    ValueType backgroundColor = ColorValue(0.f, 0.f, 0.f, 0.5f);
    ValueType textColor = ColorValue(1.f, 1.f, 1.f, 1.f);
    ValueType antiSpam = BoolValue(true);
    ValueType animationSpeed = FloatValue(0.2f);
    ValueType messageDuration = FloatValue(8.f);
    ValueType textSize = FloatValue(18.f);

    SDK::UIControl* hiddenChatPanel = nullptr;
    SDK::UIControl* hiddenChatRoot = nullptr;
    float originalChatX = 0.f;
    bool vanillaChatHidden = false;
};
