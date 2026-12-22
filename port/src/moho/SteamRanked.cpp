#include "SteamConnObject.h"
#include "GSMDataCopy.h"
#include "GSMPlayerScore.h"
#include "RankedMenu.h"
#include "SteamPlayerStats.h"
#include "SteamRating.h"
#include "gpg/Time.h"
#include <algorithm>

namespace Moho {
void SteamConnObject::RecoverRanking(SteamPlayerStats& stats) {
    // LaunchGame marks the current game as started. Without a matching
    // completion, each recorded round counts as a loss on the next search.
    if (stats.Integer(0xad)==stats.Integer(0xae)) return;
    unsigned rounds=unsigned(stats.Integer(0xb1));
    const unsigned index=unsigned(stats.Integer(0xb0));
    float opponent=stats.Float(0xaf),player=stats.Float(index);
    for (;rounds;--rounds) AdjustSteamRatings(player,opponent,false);
    stats.SetFloat(index,player);
    stats.SetInteger(0xad,0);
    stats.SetInteger(0xae,0);
    GSMPlayerScore score;
    if (mServices.friends.localUser) score.user=mServices.friends.localUser();
    if (mServices.rankedScore) mServices.rankedScore(score,index);
    stats.Store();
}

bool SteamConnObject::StartRanked(const GSMGameData& game,const RankedRequest& request) {
    std::lock_guard lock(mMutex);
    const auto& enabled=mServices.games.allowMultiplayer;
    if (!enabled || !enabled() || !Connected()) return false;
    auto* stats=mServices.playerStats?mServices.playerStats():nullptr;
    if (!stats) return false;
    if (!stats->Ready()) {
        stats->Request();
        return false;
    }
    if (mLobby.state!=0) return false;
    RecoverRanking(*stats);
    mLobby.rating=LobbyState::Rank(stats->Float(request.mode?178:101));
    StartSearch(game,request,true);
    return true;
}

bool SteamConnObject::StartQuickMatch(const GSMGameData& game,const RankedRequest& request) {
    std::lock_guard lock(mMutex);
    const auto& enabled=mServices.games.allowMultiplayer;
    if (!enabled || !enabled() || !Connected() || mLobby.state!=0) return false;
    mLobby.range=400.0f;
    StartSearch(game,request,false);
    return true;
}

void SteamConnObject::StartSearch(const GSMGameData& game,const RankedRequest& request,bool ranked) {
    auto& lobby=mLobby;
    lobby.ladder=request.mode;
    lobby.faction=unsigned(request.faction);
    lobby.flag200=request.challenge;
    gsm::AssignGame(mPending,game);
    const float center=float(int(lobby.rating)),low=center-lobby.range;
    mPending.mUnknown19C=true;
    mPending.mUnknown1A0=ranked?3:4;
    mPending.mUnknown1A5=ranked && !lobby.ladder;
    mPending.mUnknown1A8=low<0.0f?0.0f:low;
    mPending.mUnknown1AC=center+lobby.range;
    lobby.kind=ranked?2:1;
    lobby.state=1;
    lobby.progress=ranked?1:7;
    // The pending lobby uses the old spread. The notification uses the new one.
    if (ranked) lobby.range=lobby.ladder?5000.0f:32.0f;
    mKnown.clear();                                                         // 0xafc1e0
    std::fill_n(lobby.values208,4,0.0f);
    lobby.flag218=lobby.flag219=lobby.flag21C=false;
    lobby.action=0;
    lobby.Notify(mServices,Player(),nullptr,0);
    mCreatedAt=mServices.ticks?mServices.ticks():gpg::time::GetTicks();
}

GSMGameData SteamConnObject::PendingMatch() const {
    std::lock_guard lock(mMutex);
    return mPending;
}

void SteamConnObject::StopRanked() {
    // A worker completion can enter the owner, so wait before taking its lock.
    mGames.Stop();
    {
        std::lock_guard lock(mMutex);
        mLobby.kind=mLobby.progress=0;
    }
    if (mServices.requestExit) mServices.requestExit(2,false);
}
void SteamConnObject::StopQuickMatch() {
    mGames.Stop();
    if (mServices.requestExit) mServices.requestExit(2,false);
}
} // namespace Moho
