#include "pch.h"
#include "PingDisplay.h"
#include "mc/common/network/RemoteConnectorComposite.h"

PingDisplay::PingDisplay()
    : TextModule("PingDisplay", LocalizeString::get("client.textmodule.pingDisplay.name"),
                 LocalizeString::get("client.textmodule.pingDisplay.desc"), HUD) {
    this->suffix = TextValue(L" ms");
}

std::wstringstream PingDisplay::text(bool isDefault, bool inEditor) {
    std::wstringstream wss;
    int dPing = 0;

    auto* connectionInfo = SDK::RemoteConnectorComposite::getConnectionInfo();
    auto* client = SDK::ClientInstance::get();
    if (connectionInfo && !connectionInfo->hostIpAddress.empty() && client && client->packetSender &&
        client->packetSender->networkSystem) {
        for (const auto& connection : client->packetSender->networkSystem->getConnections()) {
            if (connection == nullptr || connection->shouldSkip || connection->networkPeer == nullptr) continue;

            const auto status = connection->networkPeer->getNetworkStatus();
            dPing = static_cast<int>(status.averagePing);
            break;
        }
    }

    wss << dPing;
    return wss;
}
