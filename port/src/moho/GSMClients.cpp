#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMPlayerData.h"
#include "ClientManager.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
std::unique_ptr<IClientManager> GSMConnection::CreateClients(
        const GSMPlayerData& local,int speed,bool allowChanges,
        const std::vector<GSMPlayerData>& remote) {
    std::lock_guard lock(mMutex);
    auto result=CreateClientManager(unsigned(remote.size())+1,speed,allowChanges,mConnector);
    mConnector.reset();
    result->AddLocal(local.mUnknown40.c_str(),local.mUnknown18,local.mUnknown10,local.mUnknown30);
    for (const auto& player:remote) {
        auto it=mPeers.find(player.mUnknown10);
        if (it==mPeers.end()) {
            gpg::LOG_Printf("Unable to find a net connection for remote player %s[%d]",
                            player.mUnknown40.c_str(),int(player.mUnknown10));
            continue;
        }
        auto* peer=it->second;
        if (mAdapter) {
            peer->Unregister(110,120,*mAdapter);
            peer->Unregister(130,200,*mAdapter);
        }
        result->AddNet(player.mUnknown40.c_str(),player.mUnknown18,player.mUnknown10,
                       player.mUnknown30,*peer);
        mPeers.erase(it);
    }
    // The original iterates a copy. Disconnect may reenter the lobby.
    const auto remaining=mPeers;
    for (const auto& entry:remaining) entry.second->Disconnect();
    mPeers.clear();
    return result;
}
} // namespace Moho
