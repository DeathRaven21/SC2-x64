#include "GameSessionManager.h"
#include <set>

const GSMPlayerData* GameSessionManager::FindSlot(unsigned char slot) const {
    std::lock_guard lock(mMutex);
    // Multiple records can share a slot. The original always takes the
    // first entry in insertion order, including on a rebalanced tree.
    auto it=mGame.mPlayers.lower_bound(slot);
    return it==mGame.mPlayers.end() || it->first!=slot ? nullptr:&it->second;
}
bool GameSessionManager::FirstOpenSlot(unsigned char& slot) const {
    std::lock_guard lock(mMutex);
    for (unsigned char i=0;i<mGame.mUnknown24;++i)
        if (!FindSlot(i)) {
            slot=i;
            return true;
        }
    return false;
}
unsigned char GameSessionManager::PlayerCount() const {
    std::lock_guard lock(mMutex);
    unsigned char count=0;
    for (const auto& entry:mGame.mPlayers)
        if (!entry.second.mUnknown2B) ++count;
    return count;
}
unsigned char GameSessionManager::TeamCount() const {
    std::lock_guard lock(mMutex);
    unsigned char count=0;
    std::set<int> teams;
    for (const auto& entry:mGame.mPlayers) {
        const auto& player=entry.second;
        if (player.mUnknown2B) continue;
        // Unassigned players each count as a separate side.
        if (player.mUnknown24==-1 || teams.insert(player.mUnknown24).second) ++count;
    }
    return count;
}
bool GameSessionManager::PlayerChanged(const GSMPlayerData& a,const GSMPlayerData& b) {
    // Only the fields compared by the roster refresh participate here.
    return a.mUnknown10!=b.mUnknown10 || a.mUnknown40!=b.mUnknown40 ||
           a.mUnknown28!=b.mUnknown28 || a.mUnknown29!=b.mUnknown29 ||
           a.mUnknown14!=b.mUnknown14 || a.mUnknown5C!=b.mUnknown5C ||
           a.mUnknown2A!=b.mUnknown2A || a.mUnknown2B!=b.mUnknown2B ||
           a.mUnknown18!=b.mUnknown18 || a.mUnknown30!=b.mUnknown30 ||
           a.mUnknown2C!=b.mUnknown2C || a.mDifficulty!=b.mDifficulty ||
           a.mUnknown20!=b.mUnknown20 || a.mUnknown1C!=b.mUnknown1C ||
           a.mUnknown24!=b.mUnknown24;
}
