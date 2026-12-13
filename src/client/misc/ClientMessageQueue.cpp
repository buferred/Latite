#include "pch.h"
#include "ClientMessageQueue.h"
#include "util/Logger.h"
#include "mc/common/client/player/LocalPlayer.h"
#include "mc/common/client/game/ClientInstance.h"
#include "client/Latite.h"
#include <atomic>

void ClientMessageQueue::doPrint(int numMessages) {
    lock.lock();
    int msgs = 0;
    for (auto it = messages.begin(); it != messages.end();) {
        if (msgs >= numMessages) break;

        auto& msg = *it;
        auto cInst = SDK::ClientInstance::get();
        auto lp = cInst->getLocalPlayer();
        if (lp) {
            LatiteClientMessageEvent ev { msg };
            Eventing::get().dispatch(ev);

            cInst->getGuiData()->displayClientMessage(
                std::string(msg)); // new string has to be created as it crashes otherwise
            messages.erase(it);
            continue;
        }
        ++it;
        msgs++;
    }
    lock.unlock();
}

void ClientMessageQueue::push(std::string const& message) {
    this->lock.lock();
    this->messages.push_back(message);
    this->lock.unlock();
}

void ClientMessageQueue::push(std::wstring const& message) {
    push(util::WStrToStr(message));
}

void ClientMessageQueue::display(std::string const& message) {
    if (Latite::get().gameVersion == "1.26.70") {
        static std::atomic<bool> warned { false };
        if (!warned.exchange(true, std::memory_order_acq_rel)) {
            Logger::Warn("[Chat] Client message display skipped: 1.26.70 GuiData display ABI is unverified.");
        }
        return;
    }

    auto cInst = SDK::ClientInstance::get();
    auto lp = cInst->getLocalPlayer();
    if (lp) {
        LatiteClientMessageEvent ev { message };
        Eventing::get().dispatch(ev);
        cInst->getGuiData()->displayClientMessage(message);
    }
}

void ClientMessageQueue::display(std::wstring const& message) {
    display(util::WStrToStr(message));
}
