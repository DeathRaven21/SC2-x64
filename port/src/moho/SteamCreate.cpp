#include "SteamConnObject.h"
#include "GSMDataCopy.h"
#include "SteamPlayerStats.h"
#include "gpg/Log.h"
#include <algorithm>

namespace Moho {
bool SteamConnObject::Begin(const GSMGameData& game) {
    std::lock_guard lock(mMutex);
    if (!Connected() || mLobby.state) return false;
    if (game.mUnknownD1) {
        mLobby.kind=0;
        gsm::AssignGame(mPending,game);
        mLobby.Create(mServices,mCallbacks,mPending);
    } else mLobby.state=3;
    if (mServices.requestLeaderboards) mServices.requestLeaderboards();
    return true;
}

void SteamConnObject::LobbyState::Create(const Services& s,SteamConnectionCallbacks& callbacks,
                                         const GSMGameData& game) {           // 0xb018f0
    const unsigned mode=game.mUnknown1A0;
    const int visibility=mode==3 || mode==4?3:2;
    unsigned slots=game.mUnknown24;
    if (mode==3) slots=unsigned(ladder)<=2?2:ladder==3?8:0;
    Id request=s.createLobby?s.createLobby(visibility,slots):0;
    gpg::LOG_Printf("8 SteamMatchmaking()->CreateLobby()");
    state=2;
    callbacks.created.Set(request);
    callbacks.data.Set(request);
    Id local=s.friends.localUser?s.friends.localUser():0;
    gpg::LOG_Printf("Create lobby as: %d",std::int32_t(local));
}

GSMPlayerData SteamConnObject::LobbyState::RankedPlayer(const Services& s,
                                                       const FrontendPlayer& self,
                                                       unsigned index) const {
    GSMPlayerData player;
    player.mUnknown40=self.PlatformName().Text();
    player.mId=s.friends.localUser?static_cast<long long>(s.friends.localUser()):0;
    player.mUnknown0C=float(int(rating));
    player.mUnknown10=index;
    player.mUnknown29=static_cast<unsigned char>(faction);
    player.mUnknown2A=true;
    player.mUnknown2B=false;
    player.mUnknown36=static_cast<unsigned char>(flag200)!=0;
    auto* stats=s.playerStats?s.playerStats():nullptr;
    float disconnects=stats?float(stats->Integer(0xb3)):0.f;
    float completed=stats?float(stats->Integer(0xb4)):0.f;
    player.mUnknown38=std::max(1.f,disconnects)/std::max(1.f,completed);
    return player;
}

void SteamConnObject::LobbyState::Created(const Services& s,const FrontendPlayer& self,
                                          const GSMGameData& pending,Id lobby,unsigned result) {
    if (state!=2) {
        if (result==1) {
            if (s.leaveLobby) s.leaveLobby(lobby);
            gpg::LOG_Printf("9 SteamMatchmaking()->LeaveLobby( %llu )",
                            static_cast<unsigned long long>(lobby));
        }
        return;
    }
    if (result!=1) {
        if (s.hostResult) s.hostResult(false,0x80);
        if (kind==1 && progress==2) progress=4;
        return;
    }
    id=lobby;
    if ((kind==1 && progress==2) || kind==2) {
        auto player=RankedPlayer(s,self,0);
        auto* manager=s.createLobbyHost?s.createLobbyHost(pending,player):nullptr;
        if (!manager) {
            Notify(s,self,nullptr,5);
            return;
        }
        state=3;
        if (kind==1) progress=3;
        else Notify(s,self,manager,1);
    }
    state=3;
    Publish(s,pending);
    if (s.hostResult) s.hostResult(true,0);
    if (pending.mUnknownD1 && s.startVoice && s.localPlayer) s.startVoice(s.localPlayer());
}
} // namespace Moho
