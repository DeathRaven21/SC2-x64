#include "SCGameSessionManager.h"
#include "SCGameContainers.h"
#include <stdexcept>

namespace Moho {
void SCGameSessionManager::CheckPlayerListSize(std::size_t size) {              // 0xc966c0
    if (size>=0xffffffffu/0xa4) throw std::length_error("list<T> too long");
}

bool SCGameSessionManager::RefreshMap() {
    std::lock_guard lock(mMutex);
    if (!GameSessionManager::RefreshMap()) return false;
    if (!Active()) return true;

    // Both loops append to the same list at 0xc91545 and 0xc915b2. The
    // second list stays empty. Preserve map traversal order in each pass.
    gsm::MapPlayers ordered;
    for (bool human:{true,false}) {
        for (const auto& item:mGame.mPlayers) {
            const auto& player=item.second;
            if (player.mUnknown2A!=human) continue;
            CheckPlayerListSize(ordered.size());
            ordered.push_back(player);
        }
    }
    mGame.mPlayers.clear();
    mGame.mUnknown25=0;
    unsigned char slot=0;
    for (auto& player:ordered) {
        player.mUnknown28=player.mUnknown35=slot;
        mGame.mPlayers.emplace(slot,player);
        if (player.mUnknown2A) ++mGame.mUnknown25;
        ++slot;
    }
    return true;
}
} // namespace Moho
