#include "pch.h"
#include "RemoteConnectorComposite.h"
#include "PacketSender.h"
#include "mc/common/client/game/ClientInstance.h"
#include "util/Logger.h"
#include <limits>

namespace {
    bool IsReadableRange(const void* pointer, size_t size) {
        const uintptr_t address = reinterpret_cast<uintptr_t>(pointer);
        if (!pointer || address < 0x10000 || size == 0) return false;
        if (size > std::numeric_limits<uintptr_t>::max() - address) return false;

        MEMORY_BASIC_INFORMATION info {};
        if (VirtualQuery(pointer, &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT ||
            (info.Protect & PAGE_GUARD) != 0) {
            return false;
        }

        const DWORD protection = info.Protect & 0xFF;
        const bool readable = protection == PAGE_READONLY || protection == PAGE_READWRITE ||
                              protection == PAGE_WRITECOPY || protection == PAGE_EXECUTE_READ ||
                              protection == PAGE_EXECUTE_READWRITE || protection == PAGE_EXECUTE_WRITECOPY;
        if (!readable) return false;

        const uintptr_t regionStart = reinterpret_cast<uintptr_t>(info.BaseAddress);
        if (info.RegionSize > std::numeric_limits<uintptr_t>::max() - regionStart) return false;
        const uintptr_t regionEnd = regionStart + info.RegionSize;
        return address >= regionStart && address < regionEnd && size <= regionEnd - address;
    }

    bool IsExecutableAddress(const void* pointer) {
        const uintptr_t address = reinterpret_cast<uintptr_t>(pointer);
        if (!pointer || address < 0x10000) return false;

        MEMORY_BASIC_INFORMATION info {};
        if (VirtualQuery(pointer, &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT ||
            (info.Protect & PAGE_GUARD) != 0) {
            return false;
        }

        const DWORD protection = info.Protect & 0xFF;
        switch (protection) {
        case PAGE_EXECUTE:
        case PAGE_EXECUTE_READ:
        case PAGE_EXECUTE_READWRITE:
        case PAGE_EXECUTE_WRITECOPY:
            return true;
        default:
            return false;
        }
    }

    void WarnInvalidNetworkPointer(const char* field, const void* pointer) {
        static std::atomic_bool warningLogged { false };
        if (warningLogged.exchange(true, std::memory_order_acq_rel)) return;

        Logger::Warn("Skipping server connection metadata: {} is not a readable 1.26.70 object ({}).", field,
                     reinterpret_cast<uintptr_t>(pointer));
    }
}

SDK::RemoteConnectorComposite* SDK::RemoteConnectorComposite::get() {
    // These members were not verified in the supplied 1.26.70.3 layout. Validate every dereference:
    // the previous build read PacketSender::networkSystem as 0x1 and then dereferenced 0x121.
    auto* clientInstance = ClientInstance::get();
    if (!IsReadableRange(clientInstance, sizeof(void*))) return nullptr;

    auto** packetSenderField = reinterpret_cast<PacketSender**>(reinterpret_cast<uintptr_t>(clientInstance) + 0x1F0);
    if (!IsReadableRange(packetSenderField, sizeof(*packetSenderField))) return nullptr;

    auto* packetSender = *packetSenderField;
    if (!IsReadableRange(packetSender, 0x28)) return nullptr;

    auto** networkSystemField = reinterpret_cast<NetworkSystem**>(reinterpret_cast<uintptr_t>(packetSender) + 0x20);
    if (!IsReadableRange(networkSystemField, sizeof(*networkSystemField))) return nullptr;

    auto* networkSystem = *networkSystemField;
    if (!IsReadableRange(networkSystem, 0x128)) {
        WarnInvalidNetworkPointer("PacketSender::networkSystem", networkSystem);
        return nullptr;
    }

    auto** remoteConnectorField =
        reinterpret_cast<RemoteConnectorComposite**>(reinterpret_cast<uintptr_t>(networkSystem) + 0x120);
    if (!IsReadableRange(remoteConnectorField, sizeof(*remoteConnectorField))) return nullptr;

    auto* composite = *remoteConnectorField;
    if (!IsReadableRange(composite, 0xA0)) return nullptr;
    return composite;
}

SDK::RemoteConnector* SDK::RemoteConnectorComposite::getActiveConnector() {
    if (!IsReadableRange(this, 0xA0)) return nullptr;

    auto* ownerControlBlock = hat::member_at<uint8_t*>(this, 0x78);
    auto* networkSessionOwner = hat::member_at<void*>(this, 0x88);
    if (!IsReadableRange(ownerControlBlock, sizeof(*ownerControlBlock)) || !*ownerControlBlock ||
        !IsReadableRange(networkSessionOwner, 0x20)) {
        return nullptr;
    }

    auto* sessionInfo = hat::member_at<void*>(networkSessionOwner, 0x18);
    if (sessionInfo && !IsReadableRange(sessionInfo, 0x1C)) return nullptr;

    const bool usesNetherNet = sessionInfo && hat::member_at<int>(sessionInfo, 0x18) == 2;
    auto* connector = usesNetherNet ? static_cast<RemoteConnector*>(netherNetConnector)
                                    : static_cast<RemoteConnector*>(rakNetConnector);
    if (!IsReadableRange(connector, sizeof(void*))) return nullptr;

    auto** vtable = *reinterpret_cast<void***>(connector);
    if (!IsReadableRange(vtable, sizeof(void*) * 4) || !IsExecutableAddress(vtable[3])) return nullptr;
    return connector;
}

SDK::Social::GameConnectionInfo* SDK::RemoteConnectorComposite::getConnectionInfo() {
    auto* composite = get();
    if (!composite) return nullptr;

    auto* connector = composite->getActiveConnector();
    return connector ? connector->getConnectedGameInfo() : nullptr;
}
