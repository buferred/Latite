#include "RemoteConnectorComposite.h"

SDK::RemoteConnectorComposite* SDK::RemoteConnectorComposite::get() {
    // PacketSender and NetworkSystem member offsets are not verified for Bedrock 1.26.70.3.
    // Do not dereference the stale +0x1F0 / +0x20 chain; server metadata remains unavailable until verified.
    return nullptr;
}

SDK::RemoteConnector* SDK::RemoteConnectorComposite::getActiveConnector() {
    return nullptr;
}

SDK::Social::GameConnectionInfo* SDK::RemoteConnectorComposite::getConnectionInfo() {
    return nullptr;
}
