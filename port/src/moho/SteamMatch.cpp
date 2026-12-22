#include "SteamConnObject.h"
#include "GameSessionManager.h"
#include "SteamPlayerStats.h"
#include "gpg/Log.h"

namespace Moho {
void SteamConnObject::LobbyState::Notify(const Services& s,const FrontendPlayer& self,
                                         GameSessionManager* manager,unsigned event) const {
    if (!s.match) return;
    MatchNotice note;
    note.kind=kind;
    const auto [low,high]=Bounds();
    note.minimum=static_cast<unsigned short>(low);
    note.maximum=static_cast<unsigned short>(high);
    note.rating=static_cast<unsigned short>(rating);
    note.player=self.PlatformName().Text();
    if (manager) {
        auto local=s.localPlayer?s.localPlayer():manager->LocalPlayer();
        // The local rating occupies the opponent slot until another slot is found.
        note.otherRating=static_cast<unsigned short>(Rank(local.mUnknown0C));
        GSMGameData game;
        if (manager->ReadGame(game)) {
            auto it=game.mPlayers.find(state==3?1:0);
            if (it!=game.mPlayers.end()) {
                note.otherPlayer=it->second.mUnknown40.c_str();
                note.otherRating=static_cast<unsigned short>(Rank(it->second.mUnknown0C));
            }
        }
    }
    s.match(manager,event,note);
}

bool SteamConnObject::LobbyState::Joined(const Services& s,const FrontendPlayer& self,
                                         GameSessionManager* manager) {
    if (state!=4 || !manager) return false;
    state=5;
    GSMGameData game;
    manager->ReadGame(game);
    if (game.mUnknownD1 && s.startVoice) {
        auto local=s.localPlayer?s.localPlayer():manager->LocalPlayer();
        s.startVoice(local);
    }
    if (kind==1 || kind==2) Notify(s,self,manager,4);
    if (s.requestLeaderboards) s.requestLeaderboards();
    return true;
}

bool SteamConnObject::LobbyState::Launch(const Services& s) {
    if (state!=3 && state!=5) return false;
    if (s.leaveLobby) s.leaveLobby(id);
    gpg::LOG_Printf("7 SteamMatchmaking()->LeaveLobby( %llu )",static_cast<unsigned long long>(id));
    state=6;
    if (kind!=2) return true;
    progress=18;
    auto* stats=s.playerStats?s.playerStats():nullptr;
    if (!stats) return true;
    GSMGameData game;
    if (!s.readGame || !s.readGame(game)) {
        gpg::LOG_Printf("We are missing the game data in SteamConnObject::LaunchGame");
        return false;
    }
    if (game.mUnknown1A5) {
        auto local=s.localPlayer?s.localPlayer():GSMPlayerData{};
        auto other=game.mPlayers.find(local.mUnknown10==game.mUnknown40?1:0);
        if (other==game.mPlayers.end()) return false;
        stats->SetInteger(0xad,1);
        stats->SetInteger(0xae,0);
        stats->SetFloat(0xaf,other->second.mUnknown0C);
        rankedValue=1;
        stats->SetInteger(0xb1,1);
        stats->SetInteger(0xb0,101);
        stats->Store();
    }
    return true;
}

bool SteamConnObject::Joined(GameSessionManager* manager) {
    std::lock_guard lock(mMutex);
    return mLobby.Joined(mServices,Player(),manager);
}
bool SteamConnObject::LaunchGame() {
    std::lock_guard lock(mMutex);
    return mLobby.Launch(mServices);
}
} // namespace Moho
