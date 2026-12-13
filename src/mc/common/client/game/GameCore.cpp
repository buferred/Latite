#include "pch.h"
#include "GameCore.h"

#include <atomic>

#include "Platform_GameCore.h"

SDK::GameCore* SDK::GameCore::get() {
    return nullptr;
}

HWND SDK::GameCore::getWindow() {
    static std::atomic<HWND> cached { nullptr };

    HWND window = cached.load(std::memory_order_acquire);
    if (window && IsWindow(window)) return window;

    struct Search {
        DWORD pid;
        HWND best;
        long long area;
    } search { GetCurrentProcessId(), nullptr, 0 };

    EnumWindows(
        [](HWND hwnd, LPARAM param) -> BOOL {
            auto* s = reinterpret_cast<Search*>(param);
            DWORD pid = 0;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid != s->pid || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER)) return TRUE;

            RECT r {};
            if (!GetWindowRect(hwnd, &r)) return TRUE;
            const long long area = static_cast<long long>(r.right - r.left) * (r.bottom - r.top);
            if (area > s->area) {
                s->area = area;
                s->best = hwnd;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));

    cached.store(search.best, std::memory_order_release);
    return search.best;
}
