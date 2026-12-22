#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMDataCopy.h"
#include "GSMHost.h"
#include "GSMUpdate.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "gpg/Log.h"
#include "gpg/Time.h"

namespace Moho {
unsigned GSMConnection::HostId() const {
    std::lock_guard lock(mMutex);
    return mLobby?mLobby->hostId:0;
}

bool GSMConnection::JoinGame(const GSMPlayerData& candidate,const GSMGameData& requested,
                             const GSMHostServices* host) {
    std::lock_guard lock(mMutex);
    if (mPhase!=0) return false;
    GSMGameData game;
    gsm::AssignGame(game,requested);
    auto* owner=GameSessionManager::FindPlayer(game,game.mUnknown40);
    if (!owner) gpg::LOG_Printf("Host not found in roster. Creating default.");

    // This is the player's proposal, not the host record from the game list.
    // Provider identity and profile fields replace the corresponding proposal fields.
    mPhase=2;
    auto& p=Adapter().mJoining;
    p=candidate;
    gsm::RoundPlayer(p);
    p.mUnknown2A=true;
    p.mUnknown2B=false;
    p.mUnknown10=~0u;
    auto user=host?host->user:nullptr;
    p.mUnknown40=user && user->playerName?user->playerName():"unknown";
    p.mId=user && user->userId?static_cast<long long>(user->userId()):0;
    p.mUnknown0C=GetLobbyRating(game,host?host->ratings.get():nullptr);
    p.mUnknown08=!(user?user->flag2E0:host && host->flag2E0);
    p.mUnknown3C=user && user->flag3C;
    auto lobby=mLobby?std::make_shared<Lobby>(*mLobby):std::make_shared<Lobby>();
    lobby->hostId=game.mUnknown40;
    mLobby=lobby;
    auto factory=lobby->factory;
    const auto protocol=lobby->mode==3?NETPROTO_SteamWorks:NETPROTO_UDP;
    mConnector=factory?NET_CreateConnector(*factory,protocol,0):std::weak_ptr<INetConnector>{};
    if (mConnector.expired()) return false;

    // The phase and joining record stay set if address resolution or the
    // provider request fails. A separate failure notification resets the phase.
    if (lobby->mode==1 && host && host->address) {
        unsigned address;
        unsigned short port;
        if (!host->address(game,address,port)) return false;
        auto connector=mConnector.lock();
        if (!connector) return false;
        auto* peer=connector->Connect(address,port);
        if (!peer) return false;
        Adapter().AddPending(*peer,gpg::time::GetTicks());
        gpg::LOG_Printf("ConnectionAdapter: Connecting to host %s",
                        owner?owner->mUnknown40.c_str():"Uninitialized");
        return true;
    }
    return lobby->mode==3 && user && user->acceptInvite &&
           user->acceptInvite(false,0,std::uint64_t(game.mUnknown08),std::uint64_t(game.mId));
}

void GSMConnection::ConnectLobby(std::uint64_t hostId) {
    std::lock_guard lock(mMutex);
    auto connector=mConnector.lock();
    if (!connector) return;
    auto* peer=connector->Connect(hostId);
    if (!peer) return;
    Adapter().AddPending(*peer,gpg::time::GetTicks());
    gpg::LOG_Printf("ConnectionAdapter: Connecting to steam lobby");
}

void GSMConnection::FailJoin() {
    std::lock_guard lock(mMutex);
    auto& adapter=Adapter();
    if (adapter.mReportFailure && adapter.hooks.joinResult)
        adapter.hooks.joinResult(false,0x80,nullptr);
    adapter.FailedJoin(0x80);
}
} // namespace Moho
