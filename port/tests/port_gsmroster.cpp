#include "../src/moho/GameSessionManager.h"
#include "gsmroster_fixture.h"
#include "gsmgame_native.h"
namespace roster {
struct Native {
    void Test(Trial t) {
        GSMGameData game;
        game.mUnknown24=t.Limit();
        for (U j=0;j<t.Count();++j) {
            auto& player=game.mPlayers.emplace(t.Slot(j),GSMPlayerData{})->second;
            player.mUnknown10=t.Id(j);
            player.mUnknown24=t.Team(j);
            player.mUnknown28=t.Slot(j);
            player.mUnknown2B=t.Observer(j);
        }
        auto session=GameSessionManager::Create(game,t.Id(0));
        for (auto it=game.mPlayers.rbegin();it!=game.mPlayers.rend();++it)
            std::printf("r%u.%u ",U(it->first),it->second.mUnknown10);
        auto& s=*session;
        Byte free=0xb5;
        bool has=s.FirstOpenSlot(free);
        std::printf("%u %u %u %u",U(s.PlayerCount()),U(s.TeamCount()),U(has),U(free));
        for (U j=0;j<12;++j) {
            auto player=s.FindSlot(t.Query(j));
            std::printf(" %u",player?player->mUnknown10:~U{});
        }
        GSMPlayerData a;
        gsmplayer::Transfer(a,t.i,false);
        auto b=a;
        Difference(t.i,[&](U,auto value,auto member) { member(b)=value; });
        Check(!s.PlayerChanged(a,a));
        std::printf(" %u %u",U(s.PlayerChanged(a,b)),U(s.PlayerChanged(b,a)));
    }
};
} // namespace roster
int main(int argc,char** argv) { return roster::Run<roster::Native>(argc,argv); }
