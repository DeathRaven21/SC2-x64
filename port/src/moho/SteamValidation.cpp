#include "SteamConnObject.h"
#include "GameSessionManager.h"
#include "gpg/Log.h"

namespace Moho {
bool SteamConnObject::LobbyState::Validate(const GSMPlayerData& player) {
    if (kind!=2) return true;
    if (state==3) {
        if (!(progress>=5 && progress<=9) && progress!=11) {
            gpg::LOG_Printf("We have accepted a remote connection while hosting a ranked session but we do not have a valid state");
            return false;
        }
        const float center=float(int(rating)),low=center-range,high=center+range;
        // Unlike the displayed search interval the admission test does not clamp to zero.
        if (low>player.mUnknown0C || player.mUnknown0C>high) {
            gpg::LOG_Printf("We are rejecting a connection from %s, because their ranking of %f does not fit within our min[%d] and max[%d]",
                            player.mUnknown40.c_str(),double(player.mUnknown0C),int(Rank(low)),int(Rank(high)));
            return false;
        }
    } else if (state!=4) {
        gpg::LOG_Printf("We have accepted a remote connection while but we do not have a valid connection adapter state state (must be Hosting or Joining)");
        return false;
    }
    progress=17;
    action=3;
    return true;
}

bool SteamConnObject::Validate(const GSMPlayerData& player) {
    LobbyState state;
    {
        std::lock_guard lock(mMutex);
        if (!mLobby.Validate(player)) return false;
        if (mLobby.kind!=2) return true;
        state=mLobby;
    }
    // A match handler can detach the current session or close this provider.
    auto notify=[&](GameSessionManager* session) { state.Notify(mServices,Player(),session,3); };
    if (mServices.withManager) mServices.withManager(notify);
    else notify(nullptr);
    return true;
}

bool SteamConnObject::LobbyState::Remove(const Services& s,const GSMPlayerData& player) {
    if (state==3) {
        if (kind!=2 || progress!=17) return true;
        GSMGameData game;
        if (s.readGame && s.readGame(game) && GameSessionManager::FindPlayer(game,player.mUnknown10)) {
            gpg::LOG_Printf("Aw snap, we lost a player");
            progress=5;
        }
    } else if (state==4 || state==5) {
        GSMGameData game;
        if (s.readGame && s.readGame(game) && player.mUnknown10==game.mUnknown40) {
            gpg::LOG_Printf("Aw damn, we lost our host");
            if (s.leaveLobby) s.leaveLobby(id);
            gpg::LOG_Printf("12 SteamMatchmaking()->LeaveLobby( %llu )",static_cast<unsigned long long>(id));
            if (s.failJoin) s.failJoin();
            if (kind==2) {
                state=1;
                progress=16;
            }
        }
    }
    return true;
}

bool SteamConnObject::Remove(const GSMPlayerData& player) {
    const auto prior=Snapshot();
    auto after=prior;
    after.Remove(mServices,player);
    if (prior.state!=after.state || prior.progress!=after.progress) {
        std::lock_guard lock(mMutex);
        // Do not overwrite a new lobby entered by the callback.
        if (mLobby.id==prior.id && mLobby.state==prior.state && mLobby.kind==prior.kind &&
            mLobby.progress==prior.progress && mLobby.expected==prior.expected) {
            mLobby.state=after.state;
            mLobby.progress=after.progress;
        }
    }
    return true;
}

bool SteamConnObject::LobbyState::AcceptConnection(Id peer) const {
    if (state==3 || state==5) return true;
    gpg::LOG_Printf("Connection requested by %d, but state is not in lobby",int(peer));
    return false;
}
bool SteamConnObject::AcceptConnection(Id peer) const { return Snapshot().AcceptConnection(peer); }
} // namespace Moho
