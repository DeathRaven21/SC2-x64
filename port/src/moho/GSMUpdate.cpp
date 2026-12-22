#include "GSMUpdate.h"
#include "GSMConnectionAdapter.h"
#include "GSMDataCopy.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "SessionExit.h"
#include "gpg/Log.h"

namespace Moho {
void GSMConnection::QueueInvite(std::uint64_t id228,std::uint64_t id230,unsigned value238,
                                const GSMPlayerData& player,bool platform) {
    std::lock_guard lock(mMutex);
    if (!mPoll) mPoll=std::make_shared<PollState>();
    auto& inv=mPoll->invitation;
    inv.id228=id228;
    inv.id230=id230;
    inv.value238=static_cast<unsigned char>(value238);
    SetMode(3,platform);
    inv.player=player;
    gsm::RoundPlayer(inv.player);
    mPoll->inviteQueued=true;
}

bool GSMConnection::InviteQueued() const {
    std::lock_guard lock(mMutex);
    return mPoll && mPoll->inviteQueued;
}

GSMPlayerData GSMConnection::InvitationPlayer() const {
    std::lock_guard lock(mMutex);
    return mPoll?mPoll->invitation.player:GSMPlayerData{};
}

GSMPlayerData GSMConnection::JoiningPlayer() const {
    std::lock_guard lock(mMutex);
    return mAdapter?mAdapter->mJoining:GSMPlayerData{};
}

void GSMConnection::AcceptInvitation(const GSMUpdateServices& host) {
    std::lock_guard lock(mMutex);
    if (mPhase) return;
    if (!mPoll) mPoll=std::make_shared<PollState>();
    auto& adapter=Adapter();
    mPoll->notifyInvitation=true;
    adapter.mReportFailure=true;
    auto& p=adapter.mJoining;
    p.mUnknown2A=true;
    p.mUnknown2B=false;
    p.mUnknown10=~0u;
    p.mUnknown40=host.playerName?host.playerName():"unknown";
    p.mId=host.userId?static_cast<long long>(host.userId()):0;
    p.mUnknown08=!host.flag2E0;
    p.mUnknown3C=host.flag3C;
    if (mLobby && mLobby->hostId) {
        auto lobby=std::make_shared<Lobby>(*mLobby);
        lobby->hostId=0;
        mLobby=std::move(lobby);
    }
    const auto& inv=mPoll->invitation;
    auto factory=mLobby?mLobby->factory:nullptr;
    mConnector=factory?NET_CreateConnector(*factory,NETPROTO_SteamWorks,
                      static_cast<unsigned short>(inv.value238>>16)):std::weak_ptr<INetConnector>{};
    auto connector=mConnector.lock();
    if (connector && host.acceptInvite &&
        host.acceptInvite(true,static_cast<unsigned char>(inv.value238),inv.id230,inv.id228)) {
        gpg::LOG_Printf("ConnectionAdapter: Accepting invite from host");
        mPhase=2;
    }
}

void GSMConnection::QueueProviderLoss() {
    std::lock_guard lock(mMutex);
    mProviderLost=true;
}

void GSMConnection::HandleProviderLoss(SessionExit& exit) {
    std::lock_guard lock(mMutex);
    mProviderLost=false;
    GSMGameData game;
    if (!mPhase || !mCurrent || !mCurrent->ReadGame(game) || game.mUnknownDD || !game.mUnknownD1)
        return;
    if (mPhase<=3) exit.Request(3);
    else if (mPhase==4) {
        if (auto callback=exit.GameCallback()) callback(game);
    }
}

void GSMConnection::RequestDisconnect(SessionExit& exit) {
    std::lock_guard lock(mMutex);
    GSMGameData game;
    if (mPhase && mCurrent && mCurrent->ReadGame(game) &&
        (game.mUnknownDD || game.mUnknownD1 || mPhase==4))
        exit.Request(4);
}

void GSMConnection::QueuePlayer(unsigned id) {
    std::lock_guard lock(mMutex);
    mPendingPlayer=id;
}

void GSMConnection::ProcessEvents(SessionExit& exit,const GSMUpdateServices& host) {
    std::unique_lock lock(mMutex);
    if (mCurrent && mPendingPlayer!=~0u) {
        if (host.pendingPlayer) host.pendingPlayer(mPendingPlayer);
        mPendingPlayer=~0u;
    }
    if (mAdapter && mAdapter->mCloseQueued) {
        mAdapter->mCloseQueued=false;
        CloseConnector(lock);
    }
    if (mProviderLost) {
        HandleProviderLoss(exit);
        if (auto callback=exit.GameCallback()) {
            GSMGameData game;
            if (mCurrent) mCurrent->ReadGame(game);
            callback(game);
        }
    }
    if (exit.Pending()) exit.Apply();
    if (mPoll && mPoll->notifyInvitation) {
        mPoll->notifyInvitation=false;
        if (host.invitationStarted) host.invitationStarted();
    }
    if (mPoll && mPoll->inviteQueued) {
        mPoll->inviteQueued=false;
        AcceptInvitation(host);
    }
}
} // namespace Moho
