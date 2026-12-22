#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "NetConnector.h"

namespace Moho {
std::weak_ptr<INetConnector> GSMConnection::Connector() const {
    std::lock_guard lock(mMutex);
    return mConnector;
}

bool GSMConnection::OpenSteamConnector(const GSMGameData& game) {
    std::lock_guard lock(mMutex);
    auto factory=mLobby?mLobby->factory:nullptr;
    mConnector=factory?NET_CreateConnector(*factory,NETPROTO_SteamWorks,game.mUnknown44)
                      :std::weak_ptr<INetConnector>{};
    return !mConnector.expired();
}

bool GSMConnection::Start(const GSMGameData& game,unsigned flags) {
    std::lock_guard lock(mMutex);
    auto lobby=mLobby;
    if (lobby && lobby->mode==3 && lobby->beginSteam) {
        lobby->beginSteam(game);
        lobby=mLobby;
    }
    if (lobby && lobby->mode==1 && lobby->beginLAN) {
        lobby->beginLAN(game,flags);
        lobby=mLobby;
    }
    if (game.mUnknownD1 && lobby) {
        if ((lobby->mode==2 && lobby->udpProvider) || (lobby->mode==1 && lobby->beginLAN)) {
            auto factory=lobby->factory;
            mConnector=factory?NET_CreateConnector(*factory,NETPROTO_UDP,game.mUnknown44)
                              :std::weak_ptr<INetConnector>{};
            if (mConnector.expired()) return false;
        } else if (lobby->mode==3 && lobby->beginSteam && !OpenSteamConnector(game)) {
            return false;
        }
    }
    mPhase=1;
    return true;
}
} // namespace Moho

bool GameSessionManager::StartHostedGame(unsigned flags) {
    std::lock_guard lock(mMutex);
    auto transport=mTransport;
    if (!transport || !transport->connection) return false;
    auto link=transport->connection;
    link->Attach(this);
    if (!link->Start(mGame,flags)) return false;
    mState=1;
    if (!link->AnnounceLaunch()) return false;
    mState=2;
    return true;
}
