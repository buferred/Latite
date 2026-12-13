#pragma once

#include <cstddef>
#include <cstdint>
#include "util/memory.h"

namespace SDK {
    struct NetworkStatus {
        int32_t level{};
        uint32_t reserved0{};
        int64_t currentPing{};
        int64_t averagePing{};
        int32_t maxBps{};
        float packetLoss{};
        float averagePacketLoss{};
        char padding[0xDC]{};
    };

    static_assert(offsetof(NetworkStatus, currentPing) == 0x08);
    static_assert(offsetof(NetworkStatus, averagePing) == 0x10);
    static_assert(sizeof(NetworkStatus) == 0x100);

    class NetworkPeer {
    public:
        NetworkStatus getNetworkStatus() {
            NetworkStatus status{};
            memory::callVirtual<void, NetworkStatus&>(this, 2, status);
            return status;
        }
    };
}
