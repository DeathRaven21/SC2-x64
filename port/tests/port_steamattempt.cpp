#include "SteamPlayerStats.h"
#include "steamowner_native.h"
#include "steamattempt_fixture.h"
#include "gsmgame_native.h"

namespace steamattempt {
using namespace Moho;
inline SteamPlayerStats* stats=nullptr;
struct Native : Runtime {
    Case& c;
    SteamConnObject::LobbyState state;
    SteamConnObject::Services services;
    SteamConnObject conn;
    SteamConnObject::Services Services() {
        auto s=Runtime::Services();
        s.createLobby=[this](int type,U count) { return c.Create(type,count); };
        s.playerStats=[] { return stats; };
        s.match=[](GameSessionManager* p,U event,const SteamConnObject::MatchNotice& note) {
            Check(!p);
            Case::Notify(false,event,note.minimum,note.maximum,note.player.c_str(),
                         note.rating,note.otherPlayer.c_str(),note.otherRating);
        };
        s.joinGame=[this](const GSMPlayerData& p,const GSMGameData& game) {
            Case::Game(Id(game.mId),game.mUnknown40,U(game.mPlayers.size()));
            return c.Host(Id(p.mId),p.mUnknown40.c_str(),p.mUnknown0C,p.mUnknown10,p.mUnknown29,
                          p.mUnknown2A,p.mUnknown36,p.mUnknown38);
        };
        return s;
    }
    explicit Native(Case& data):Runtime(data),c(data),services(Services()),conn(services) {}
    void Show() { Case::Status(state.action,state.progress,state.state,state.elapsed,state.range); }
    void Exercise() {
        GSMGameData game;
        gsmgame::Transfer(game,c.index,false);
        game.mUnknown1A0=c.mode();
        gsmgame::Player(game,0,c.slot(0));
        stats->SetInteger(0xb3,c.disconnects());
        stats->SetInteger(0xb4,c.completions());
        state.kind=c.ranked()?2:1;
        state.progress=1;
        state.rating=c.rating();
        state.ladder=c.ladder();
        state.faction=c.faction();
        state.flag200=c.flag();
        state.range=c.spread();
        state.Offer(services,conn.Callbacks(),conn.Player(),game);
        Show();
        for (U i=0;i<3;++i) {
            state.elapsed=0;
            if ((i+c.index/20)%2) state.WidenRange();else state.NarrowRange();
            Show();
        }
        state.progress=14;
        state.TryJoin(services,conn.Player(),game);
        Show();
    }
};
} // namespace steamattempt
int main(int argc,char** argv) {
    Moho::SteamPlayerStats stats({});
    stats.OnReceived(0,1);
    steamattempt::stats=&stats;
    return steamattempt::Run<steamattempt::Native>(argc,argv);
}
