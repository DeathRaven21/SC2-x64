#include "SCGameSessionManager.h"
#include "gpg/Log.h"
#include <algorithm>
#include <array>
#include <set>

namespace Moho {
bool SCGameSessionManager::PrepareLocalHost(const GSMGameData& game,const GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    return GameSessionManager::PrepareHost(game,player);
}

bool SCGameSessionManager::PrepareJoin(const GSMGameData& game,const GSMPlayerData& player) {
    std::lock_guard lock(mMutex);
    return GameSessionManager::PrepareJoin(game,player);
}

bool SCGameSessionManager::UpdateGame(const GSMGameData& game) {
    std::lock_guard lock(mMutex);
    return GameSessionManager::UpdateGame(game);
}

int SCGameSessionManager::DefaultAITeam() const {
    std::lock_guard lock(mMutex);
    std::set<int> free;
    for (int team=1;team<=mGame.mUnknown24;++team) free.insert(team);
    for (const auto& item:mGame.mPlayers) free.erase(item.second.mUnknown24);   // 0xc96000, 0xc96500
    if (!free.empty()) return *free.begin();
    gpg::LOG_Printf("No free team in SCGameSessionManager::FindAvailableTeam.");
    return -1;
}

void SCGameSessionManager::AssignColor(GSMPlayerData& player) const {
    std::array<bool,10> used{};
    bool conflict=false;
    for (const auto& item:mGame.mPlayers) {
        const auto& p=item.second;
        // Observers can trigger a collision but do not reserve a color.
        if (p.mUnknown10!=player.mUnknown10 && p.mUnknown1C==player.mUnknown1C)
            conflict=true;
        if (!p.mUnknown2B && unsigned(p.mUnknown1C)<used.size()) used[p.mUnknown1C]=true;
    }
    if (!conflict) return;
    auto open=std::find(used.begin(),used.end(),false);
    if (open!=used.end()) player.mUnknown1C=player.mUnknown20=int(open-used.begin());
}

bool SCGameSessionManager::AdmitPlayer(GSMPlayerData& candidate,unsigned& reason) {
    std::lock_guard lock(mMutex);
    if (mLaunching) {
        reason=0x80;
        return false;
    }
    candidate.mUnknown24=DefaultAITeam();
    AssignColor(candidate);
    return GameSessionManager::AdmitPlayer(candidate,reason);
}

bool SCGameSessionManager::Observe(const GSMPlayerData& player,unsigned& reason) {
    std::lock_guard lock(mMutex);
    if (!Active() || mState!=1 || mGame.mUnknown1B4) {
        reason=0x10;
        return false;
    }
    for (auto& entry:mGame.mPlayers) {
        auto& p=entry.second;
        if (p.mUnknown10!=player.mUnknown10) continue;
        p.mUnknown2B=!p.mUnknown2B;
        if (!p.mUnknown2B) AssignColor(p);
        Publish();
        return true;
    }
    reason=0x40;
    return false;
}
} // namespace Moho
