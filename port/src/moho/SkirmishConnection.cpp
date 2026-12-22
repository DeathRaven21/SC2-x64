#include "SkirmishMenu.h"
#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"

namespace Moho {
void SkirmishMenuHost::SetConnection(const std::shared_ptr<GSMConnection>& connection) {
    if (!connection) {
        ping={};
        testPing={};
        return;
    }
    // A menu may survive the session that supplied its player list.
    std::weak_ptr<GSMConnection> weak=connection;
    ping=[weak](unsigned player) {
        auto link=weak.lock();
        return link?link->PeerLatency(player):0.f;
    };
    testPing=[weak] {
        if (auto link=weak.lock()) link->Adapter().BroadcastNetworkTest();
    };
}
} // namespace Moho
