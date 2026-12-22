#include "SteamConnObject.h"
#include "GSMConnection.h"
#include "GSMCallbacks.h"
#include "GSMConnectionAdapter.h"
#include "GSMUpdate.h"
#include "gpg/Log.h"

namespace Moho {
void SteamConnObject::Services::BindConnection(std::weak_ptr<GSMConnection> link) {
    readGame=[link](GSMGameData& game) {
        auto p=link.lock();
        return p && p->ReadGame(game);
    };
    withManager=[link](const std::function<void(GameSessionManager*)>& visit) {
        if (auto p=link.lock()) p->Adapter().WithManager(visit);
        else if (visit) visit(nullptr);
    };
    localPlayer=[link] {
        auto p=link.lock();
        return p?p->Adapter().CopyLocalPlayer():GSMPlayerData{};
    };
    joinGame=[link,host=host](const GSMPlayerData& player,const GSMGameData& game) {
        auto p=link.lock();
        auto services=host.lock();
        return p && p->JoinGame(player,game,services.get());
    };
    releaseLobbyHost=[link,release=releaseManager] {
        if (auto p=link.lock()) p->ReleaseLobbyHost(release);
    };
    createLobbyHost=[link](const GSMGameData& game,const GSMPlayerData& player) {
        auto p=link.lock();
        return p?p->CreateLobbyHost(game,player):nullptr;
    };
    hostResult=[link](bool success,unsigned reason) {
        if (auto p=link.lock()) GSMCallbacks(p).HostResult(success,reason);
    };
    connectLobby=[link](Id id) { if (auto p=link.lock()) p->ConnectLobby(id); };
    failJoin=[link] { if (auto p=link.lock()) p->FailJoin(); };
    invites.queue=[link](Id lobby,Id sender,unsigned flag,const GSMPlayerData& player,bool online) {
        if (auto p=link.lock()) p->QueueInvite(lobby,sender,flag,player,online);
    };
}

void SteamConnObject::BindJoin(GSMUpdateServices& user,std::weak_ptr<SteamConnObject> owner) {
    user.acceptInvite=[owner](bool direct,unsigned char allowOther,Id expected,Id lobby) {
        auto p=owner.lock();
        return p && p->JoinLobby(direct,allowOther,expected,lobby);
    };
}

SteamConnObject::LobbyState SteamConnObject::Snapshot() const {
    std::lock_guard lock(mMutex);
    return mLobby;
}

bool SteamConnObject::JoinLobby(bool direct,unsigned char allowOther,Id expected,Id lobby) {
    std::lock_guard lock(mMutex);
    if (mLobby.state>1) {
        gpg::LOG_Printf("JoinLobby: mState != Searching && mState != Resting");
        return false;
    }
    if (direct) mLobby.kind=3;
    mLobby.state=4;
    mLobby.expected=expected;
    mLobby.allowOther=allowOther;
    Id request=mServices.joinLobby?mServices.joinLobby(lobby):0;
    gpg::LOG_Printf("1 SteamMatchmaking()->JoinLobby( %llu )",static_cast<unsigned long long>(lobby));
    mCallbacks.entered.Set(request);
    mCallbacks.data.Set(request);
    return true;
}

void SteamConnObject::Leave(unsigned prefix,Id id) {
    if (mServices.leaveLobby) mServices.leaveLobby(id);
    gpg::LOG_Printf("%u SteamMatchmaking()->LeaveLobby( %llu )",prefix,
                    static_cast<unsigned long long>(id));
}

void SteamConnObject::Entered(Id lobby,bool failed) {
    std::lock_guard lock(mMutex);
    if (!mLobby.state) {
        if (!failed) Leave(2,lobby);
        return;
    }
    const auto retry=[&] {
        if (mLobby.kind!=1 && mLobby.kind!=2) return false;
        mLobby.state=1;
        mLobby.progress=16;
        return true;
    };
    if (failed) Leave(3,lobby);
    else {
        const auto owner=mServices.lobbyOwner?mServices.lobbyOwner(lobby):0;
        mLobby.id=lobby;
        const auto local=mServices.friends.localUser?mServices.friends.localUser():0;
        if (owner==local) {
            if (mLobby.state!=4) {
                Publish(mPending);
                return;
            }
            if (mServices.failJoin) mServices.failJoin();
            Leave(5,lobby);
            if (!retry()) mLobby.state=0;
            return;
        }
        // Only the lower account word participates in this comparison.
        if (unsigned(owner)==unsigned(mLobby.expected) || mLobby.allowOther) {
            if (mServices.connectLobby) mServices.connectLobby(owner);
            return;
        }
        const auto& name=mServices.friends.persona;
        auto wanted=name?name(mLobby.expected):std::string{};
        auto actual=name?name(owner):std::string{};
        gpg::LOG_Printf("We expected %s[%u] to be the host, but it was actually %s[%u]",
                        wanted.c_str(),unsigned(mLobby.expected),actual.c_str(),unsigned(owner));
        Leave(4,lobby);
    }
    if (mServices.failJoin) mServices.failJoin();
    retry();
}

bool SteamConnObject::LeaveLobby() {
    std::lock_guard lock(mMutex);
    Leave(6,mLobby.id);
    if (mLobby.state==4 && (mLobby.kind==1 || mLobby.kind==2)) {
        mKnown.insert(mLobby.id);
        mLobby.progress=9;
    }
    mLobby.state=0;
    return true;
}
} // namespace Moho
