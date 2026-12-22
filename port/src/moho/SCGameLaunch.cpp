#include "SCGameSessionManager.h"
#include "SCGameContainers.h"
#include "GSMConnection.h"
#include "gpg/ByteString.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstdlib>
#include <numeric>

namespace Moho {
bool SCGameSessionManager::CanLaunch(std::string& reason) const {
    // 0xc94480 probes a fresh start-position tree without inserting
    // anything. It then overwrites the reason before the connection check.
    std::lock_guard lock(mMutex);
    const gsm::StartPlayers starts;
    for (const auto& entry:mGame.mPlayers) {
        const auto& player=entry.second;
        auto it=starts.find(player.mUnknown35);
        if (it!=starts.end())
            reason=gpg::STR_Printf("%u is in the same start spot as %u\n",player.mUnknown10,it->second);
    }
    return GameSessionManager::CanLaunch(reason);
}

void SCGameSessionManager::ShuffleStarts(std::vector<int>& positions,
                                         const std::function<unsigned()>& random) {
    auto draw=[&] { return (random?random():unsigned(std::rand()))&0x7fffu; };
    for (unsigned i=1;i<positions.size();++i) {
        auto value=draw();
        for (unsigned mask=0x7fff;mask<i+1;mask=(mask<<15)|0x7fff)
            value=(value<<15)|draw();
        std::swap(positions[i],positions[value%(i+1)]);
    }
}

bool SCGameSessionManager::Launch() {
    std::lock_guard lock(mMutex);
    if (Active()) {
        if (gpg::ByteString::StartsWithNoCase(mGame.mSpawn.c_str(),"random")) {
            gpg::LOG_Printf("Assigning random start spots");
            const unsigned spots=mGame.mUnknown80,players=unsigned(mGame.mPlayers.size());
            if (spots<players) {
                gpg::LOG_Printf("%d spots available is less than %d players. We cannae launch the game.",
                                int(spots),int(players));
                return false;
            }
            gpg::LOG_Printf("%d spots available, %d players",int(spots),int(players));
            std::vector<int> starts(spots);
            std::iota(starts.begin(),starts.end(),0);
            ShuffleStarts(starts,mHost.random);
            auto at=starts.begin();
            for (auto& entry:mGame.mPlayers)
                entry.second.mUnknown35=static_cast<unsigned char>(*at++);
        }
        Publish();
        mGame.mUnknown1B4=true;
        auto link=mTransport?mTransport->connection:nullptr;
        if (link) link->RequestFinalization();
    }
    BeginCountdown();
    return true;
}
} // namespace Moho
