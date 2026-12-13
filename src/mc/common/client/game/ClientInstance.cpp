#include "pch.h"
#include "ClientInstance.h"

#include "MinecraftGame.h"
#include "mc/Addresses.h"
#include "mc/common/world/Minecraft.h"
#include "client/Latite.h"

std::atomic<SDK::ClientInstance*> SDK::ClientInstance::instance { nullptr };

SDK::ClientInstance* SDK::ClientInstance::get() {
    return instance.load(std::memory_order_acquire);
}

void SDK::ClientInstance::capture(ClientInstance* ci) noexcept {
    if (!ci) return;

    // World transitions can replace the active ClientInstance. Keep the latest instance observed by the
    // getLocalPlayer hook instead of permanently retaining the first menu-time pointer.
    instance.store(ci, std::memory_order_release);
}

SDK::MinecraftGame* SDK::ClientInstance::__get_minecraftGame() {
    return MinecraftGame::get();
}

SDK::Minecraft* SDK::ClientInstance::__get_minecraft() {
    // ClientInstance::minecraft (+0x1D0) is an unverified carried-over member on 1.26.70.3.
    if (Latite::get().gameVersion == "1.26.70") return nullptr;

    auto* mc = hat::member_at<Minecraft*>(this, 0x1D0);
    if (!mc || static_cast<void*>(mc) == static_cast<void*>(MinecraftGame::get())) return nullptr;
    return mc;
}

SDK::LevelRenderer* SDK::ClientInstance::__get_levelRenderer() {
    if (Latite::get().gameVersion == "1.26.70") return nullptr;
    return hat::member_at<LevelRenderer*>(this, 0x1E0);
}

SDK::PacketSender* SDK::ClientInstance::__get_packetSender() {
    if (Latite::get().gameVersion == "1.26.70") return nullptr;
    return hat::member_at<PacketSender*>(this, 0x1F0);
}

SDK::ClientInputHandler* SDK::ClientInstance::__get_inputHandler() {
    if (Latite::get().gameVersion == "1.26.70") return nullptr;
    return hat::member_at<ClientInputHandler*>(this, 0x200);
}

SDK::BlockSource* SDK::ClientInstance::getRegion() {
    if (Latite::get().gameVersion == "1.26.70") return nullptr;
    return memory::callVirtual<BlockSource*>(this, 0x0C);
}

SDK::LocalPlayer* SDK::ClientInstance::getLocalPlayer() {
    return memory::callVirtual<LocalPlayer*>(this, 0x0D);
}

SDK::GuiData* SDK::ClientInstance::getGuiData() {
    return hat::member_at<GuiData*>(this, 0x668);
}

SDK::Options* SDK::ClientInstance::getOptions() {
    if (Latite::get().gameVersion == "1.26.70") return nullptr;
    return hat::member_at<Options*>(this, 0xE00);
}

SDK::NonOwnerPointer<SDK::SoundPlayerInterface> SDK::ClientInstance::getSoundEngine() {
    // 1.26.70: vfunc 0x13A is now the GuiData getter, and the new slot of the sound engine getter has not been
    // verified yet. Return an empty pointer instead of calling the wrong virtual.
    return {};
}

SDK::ResourcePackManager& SDK::ClientInstance::getResourcePackManager() {
    return *memory::callVirtual<ResourcePackManager*>(this, 0x5F);
}

void SDK::ClientInstance::grabCursor() {
    reinterpret_cast<void(__fastcall*)(void*)>(Signatures::ClientInstance_grabCursor.result)(this);
}

// vtable call:
// 48 8b 80 ? ? ? ? 48 8b ce ff 15 ? ? ? ? 84 db
void SDK::ClientInstance::releaseCursor() {
    reinterpret_cast<void(__fastcall*)(void*)>(Signatures::ClientInstance_releaseCursor.result)(this);
}
