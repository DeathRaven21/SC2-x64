#include "SteamConnObject.h"

namespace Moho {
void SteamConnObject::LobbyState::Offer(const Services& s,SteamConnectionCallbacks& callbacks,
                                       const FrontendPlayer& self,const GSMGameData& pending) {
    // 0xb00a60 and 0xb00ae0 create the lobby before announcing the search.
    Create(s,callbacks,pending);
    action=1;
    Notify(s,self,nullptr,1);
}

void SteamConnObject::LobbyState::TryJoin(const Services& s,const FrontendPlayer& self,
                                         const GSMGameData& selected) {
    // 0xb00e60 and 0xb01080 both use an unassigned player ID for a join.
    auto proposal=RankedPlayer(s,self,~0u);
    if (!s.joinGame || !s.joinGame(proposal,selected)) {
        progress=9;
        return;
    }
    action=2;
    Notify(s,self,nullptr,2);
    progress=15;
}

void SteamConnObject::LobbyState::WidenRange() {                              // 0xb012a0
    if (range<5000.0f) {
        elapsed=8.0f;
        range*=1.25f;
    }
}
void SteamConnObject::LobbyState::NarrowRange() {                             // 0xb01300
    if (range>1.0f) {
        elapsed=8.0f;
        range*=0.8f;
    }
}
void SteamConnObject::WidenRange() {
    std::lock_guard lock(mMutex);
    mLobby.WidenRange();
}
void SteamConnObject::NarrowRange() {
    std::lock_guard lock(mMutex);
    mLobby.NarrowRange();
}
} // namespace Moho
