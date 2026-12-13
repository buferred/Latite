#pragma once

namespace SDK {
    class GameCore { // Made up
    public:
        CLASS_FIELD(std::string, dataPath, 0x90);

        // The old memory chain (Platform_GameCore -> +0x78) no longer exists in 1.26.70, so do not use it.
        static GameCore* get();

        // Finds the game's main window through Win32 instead of reading game memory.
        static HWND getWindow();
    };
}
