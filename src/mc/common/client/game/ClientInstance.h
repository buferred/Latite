#pragma once
#include "mc/Util.h"
#include "mc/common/utility/NonOwnerPointer.h"
#include "util/LMath.h"
#include <atomic>

namespace SDK {
    class ClientInstance {
    public:
        // 1.26.70: the old +0x1C8 / +0x1D0 slots are not trustworthy. minecraftGame comes from the captured
        // MinecraftGame::_update this-pointer and minecraft is rejected if it aliases the game object.
        __declspec(property(get = __get_minecraftGame)) class MinecraftGame* minecraftGame;
        class MinecraftGame* __get_minecraftGame();
        __declspec(property(get = __get_minecraft)) class Minecraft* minecraft;
        class Minecraft* __get_minecraft();

        __declspec(property(get = __get_levelRenderer)) class LevelRenderer* levelRenderer;
        class LevelRenderer* __get_levelRenderer();
        __declspec(property(get = __get_packetSender)) class PacketSender* packetSender;
        class PacketSender* __get_packetSender();
        __declspec(property(get = __get_inputHandler)) class ClientInputHandler* inputHandler;
        class ClientInputHandler* __get_inputHandler();
        CLASS_FIELD(struct Vec2, cursorPos, 0x5A0);

        static ClientInstance* get();
        class BlockSource* getRegion();
        class LocalPlayer* getLocalPlayer();
        class GuiData* getGuiData();
        class Options* getOptions();
        NonOwnerPointer<class SoundPlayerInterface> getSoundEngine();
        class ResourcePackManager& getResourcePackManager();
        // class ClientHMDState* getClientHMDState(); Removed in 1.21.111

        void grabCursor();
        void releaseCursor();

        // Called from a hook on a ClientInstance member function: the first this-pointer seen is the instance.
        static void capture(ClientInstance* instance) noexcept;

    private:
        static std::atomic<ClientInstance*> instance;
    };
}
