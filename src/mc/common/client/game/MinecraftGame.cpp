#include "pch.h"
#include "MinecraftGame.h"
#include "mc/common/utility/NonOwnerPointer.h"
#include "util/memory.h"
#include "mc/Addresses.h"

namespace {
    struct ClientInterface {
        void* clientInterface;
        void* unk;
        std::shared_ptr<SDK::ClientInstance> clientInstance;
    };

    static_assert(offsetof(ClientInterface, clientInstance) == 0x10);
    static_assert(sizeof(ClientInterface) == 0x20);
}

namespace {
    std::atomic<SDK::MinecraftGame*> capturedGame { nullptr };
}

SDK::MinecraftGame* SDK::MinecraftGame::get() noexcept {
    return capturedGame.load(std::memory_order_acquire);
}

void SDK::MinecraftGame::capture(MinecraftGame* game) noexcept {
    if (game) capturedGame.store(game, std::memory_order_release);
}

bool SDK::MinecraftGame::isCursorGrabbed() {
    // IMinecraftGame::getMouseGrabbed(), Minecraft 1.26.70 primary vtable slot 0x63.
    return memory::callVirtual<bool>(this, 0x63);
}

SDK::FontRepository* SDK::MinecraftGame::getFontRepository() {
    // IMinecraftGame::getFontRepository(), Minecraft 1.26.70.3 primary vtable slot 0x3F.
    // Its 24-byte NotNullNonOwnerPtr return uses the member-function ABI:
    // RCX = this, RDX = caller-provided return storage. memory::callVirtual<TRet> reverses these.
    using Getter = void(__fastcall*)(SDK::MinecraftGame*, SDK::NonOwnerPointer<SDK::FontRepository const>*);
    void** vtable = *reinterpret_cast<void***>(this);
    SDK::NonOwnerPointer<SDK::FontRepository const> repository {};
    reinterpret_cast<Getter>(vtable[0x3F])(this, &repository);
    return const_cast<SDK::FontRepository*>(repository.get());
}

SDK::ClientInstance* SDK::MinecraftGame::getPrimaryClientInstance() {
    const auto& clients = hat::member_at<std::map<uint8_t, ClientInterface>>(this, 0x9D0);
    const auto primary = clients.find(0);
    return primary != clients.end() ? primary->second.clientInstance.get() : nullptr;
}
