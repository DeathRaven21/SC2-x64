#pragma once
#include "GameSort.h"
#include "GSMPlayerData.h"
#include <vector>

namespace Moho::gsm {
// Both launch paths compare the unsigned session player ID in the map node.
// Preserve the PC ordering of equal IDs through partition and heap swaps.
inline bool LaunchPlayerLess(const GSMPlayerData* a,const GSMPlayerData* b) {
    return a->mUnknown10<b->mUnknown10;                                      // 0xad6bd0, 0xc91020
}

inline void SortLaunchPlayers(std::vector<GSMPlayerData*>& players,int budget) {
    GameSort(players.begin(),players.end(),budget,LaunchPlayerLess);
}
} // namespace Moho::gsm
