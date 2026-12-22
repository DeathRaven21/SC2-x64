#include "GameSessionManager.h"
#include "GSMDataCopy.h"
#include "gpg/Log.h"
#include <algorithm>

bool GameSessionManager::PrepareJoin(const GSMGameData& game,const GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    Moho::gsm::AssignGame(mGame,game);
    mLocalIndex=player.mUnknown10;
    mActive=false;
    mState=1;
    return true;
}

bool GameSessionManager::AdmitPlayer(GSMPlayerData& player,unsigned& reason) {
    Event check{Event::CheckPlayer};
    Event::Admission request{player,reason};
    check.player=&player;
    check.admission=&request;
    if (!Notify(check)) return false;
    player.mUnknown2A=true;
    if (!AssignSlot(player,reason)) {
        reason|=0x200;
        return false;
    }
    Event added{Event::PlayerAdded};
    added.player=&player;
    Notify(added);
    return true;
}

unsigned char GameSessionManager::FirstOpenStart() const {
    unsigned char start=0;
    const auto& slots=mGame.mPlayers;
    while (start<mGame.mUnknown80) {
        auto used=std::find_if(slots.begin(),slots.end(),[&](const auto& entry) {
            return entry.second.mUnknown35==start && !entry.second.mUnknown2B;
        });
        if (used==slots.end()) break;
        ++start;
    }
    return start;
}

bool GameSessionManager::AssignSlot(GSMPlayerData& player,unsigned& reason) {
    std::lock_guard lock(mMutex);
    auto& slots=mGame.mPlayers;
    auto& humans=mGame.mUnknown25;
    const auto limit=mGame.mUnknown24;
    const auto starts=mGame.mUnknown80;
    if ((!mGame.mUnknown154 && humans>=starts) || humans>=limit) {
        reason|=0x200;
        return false;
    }
    if (slots.size()<starts) {
        // A spectator may already be listed under the same start.
        player.mUnknown35=FirstOpenStart();
    } else if (static_cast<unsigned char>(slots.size())==humans) {
        player.mUnknown2B=true;
    } else {
        // A joining human takes the first AI slot and starting position.
        // A specified team takes precedence over the displaced AI's team.
        for (player.mUnknown28=0;player.mUnknown28<limit;++player.mUnknown28) {
            auto first=slots.lower_bound(player.mUnknown28);
            if (first==slots.end() || first->first!=player.mUnknown28 ||
                first->second.mUnknown2A) continue;
            auto& previous=first->second;
            player.mUnknown35=previous.mUnknown35;
            player.mUnknown28=previous.mUnknown28;
            if (player.mUnknown24==-1) player.mUnknown24=previous.mUnknown24;
            previous=player;
            Moho::gsm::RoundPlayer(previous);
            if (player.mUnknown2A) ++humans;
            return true;
        }
        gpg::LOG_Printf("Error: We should have been able to replace an AI but we were unable to do so.");
        reason|=0x200;
        return false;
    }
    // The original scans from slot zero, leaving limit in the candidate
    // when no slot is free. This path can still report success.
    for (player.mUnknown28=0;player.mUnknown28<limit;++player.mUnknown28) {
        if (FindSlot(player.mUnknown28)) continue;
        auto item=slots.emplace(player.mUnknown28,player);
        Moho::gsm::RoundPlayer(item->second);
        if (player.mUnknown2A) ++humans;
        break;
    }
    return true;
}
