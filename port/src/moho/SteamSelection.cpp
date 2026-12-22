#include "SteamConnObject.h"
#include "GSMDataCopy.h"
#include "gpg/Log.h"
#include <cmath>

namespace Moho {
std::list<GSMGameData>::iterator GameFinder::EraseListing(std::list<GSMGameData>& games,
                                                          std::list<GSMGameData>::iterator pos) {
    // 0xb0bd30 returns the saved successor, even for the circular list head.
    return pos==games.end()?games.begin():games.erase(pos);
}

void SteamConnObject::LobbyState::Select(std::list<GSMGameData>& games,
                                        const std::set<Id>& rejected,GSMGameData& selected) {
    // Both scans keep the last eligible game. The ranked path checks the two
    // rating intervals and compares the width minus our rating to 99999.
    auto pick=games.end();
    for (auto it=games.begin();it!=games.end();++it) {
        if (kind==2) {                                                        // 0xb00b60
            const auto center=float(int(rating)),average=it->mUnknown1B0;
            const auto low=it->mUnknown1A8,high=it->mUnknown1AC;
            if (average>range+center || center-range>average || low>center || center>high) {
                gpg::LOG_Printf("Steam returned a game that does not meet our conditions.");
                continue;
            }
            if (!(std::fabs((high-low)-center)<99999.0f)) continue;
        }
        if (!rejected.count(Id(it->mId))) pick=it;                          // 0xb00d00
    }
    if (pick==games.end()) {
        progress=11;
    } else if (kind==2 && id>Id(pick->mId)) {
        progress=5;
    } else {
        gsm::AssignGame(selected,*pick);
        GameFinder::EraseListing(games,pick);
        progress=10;
    }
}

void SteamConnObject::SelectMatch() {
    std::scoped_lock lock(mMutex,mGames.mMutex);
    if (mLobby.progress==9) mLobby.Select(mGames.mGames,mKnown,mGame);
}
} // namespace Moho
