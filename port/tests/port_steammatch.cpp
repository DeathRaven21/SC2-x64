#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "SteamPlayerStats.h"
#include "steamowner_native.h"
#include "gsmgame_native.h"
#include "steammatch_fixture.h"

namespace steammatch {
using namespace Moho;
inline SteamPlayerStats* stats=nullptr;
void CheckOwner() {
    SteamConnObject::Services s;
    auto manager=GameSessionManager::Create(GSMGameData{},0);
    SteamConnObject owner(s);
    Check(!owner.Joined(manager.get()) && !owner.InGame() && !owner.LaunchGame());
    Check(owner.JoinLobby(false,0,4,5) && owner.Joined(manager.get()));
    Check(!owner.InGame() && owner.LaunchGame() && owner.InGame());
    Check(!owner.LaunchGame());
    owner.Close();
    Check(!owner.InGame());
    // A partial roster cannot supply the second player's rating.
    SteamConnObject::LobbyState state;
    state.state=5;
    state.kind=2;
    s.playerStats=[] { return stats; };
    s.readGame=[](GSMGameData& game) { game.mUnknown1A5=true;return true; };
    Check(!state.Launch(s) && state.state==6 && !state.rankedValue);
}
struct Native : Runtime {
    Case& c;
    SteamConnObject conn;
    explicit Native(Case& data):Runtime(data),c(data),conn(Services()) {}
    void Exercise() {
        GSMGameData game;
        if (c.slotPresent(0)) gsmgame::Player(game,0,c.slot(0));
        if (c.slotPresent(1)) gsmgame::Player(game,1,c.slot(1));
        game.mUnknown40=c.key(0);
        game.mUnknownD1=c.startVoice();
        game.mUnknown1A5=c.ranked();
        auto manager=GameSessionManager::Create(game,c.key(c.index%2));
        auto link=std::make_shared<GSMConnection>();
        Check(link->Attach(manager.get()));
        auto services=Runtime::Services();
        services.BindConnection(link);
        services.playerStats=[this] { return c.stats()?stats:nullptr; };
        if (!c.readable()) services.readGame=[](GSMGameData&) { return false; };
        if (conn.Connected() && c.stats()) services.requestLeaderboards=Case::Boards;
        services.startVoice=[](const GSMPlayerData& p) { Case::Voice(p.mUnknown10,p.mUnknown40.c_str()); };
        if (c.listener()) services.match=[](GameSessionManager* session,U event,
                                           const SteamConnObject::MatchNotice& note) {
            Case::Notify(!!session,event,note.minimum,note.maximum,note.player.c_str(),note.rating,
                         note.otherPlayer.c_str(),note.otherRating);
        };
        for (U i=0xad;i<=0xb1;++i) stats->SetInteger(i,0);
        stats->SetFloat(0xaf,0);
        SteamConnObject::LobbyState state;
        state.state=c.state();
        state.kind=c.kind();
        state.id=c.Key(31);
        state.rating=c.rating();
        state.range=c.range();
        auto self=conn.Player();
        state.Notify(services,self,nullptr,7);
        state.Notify(services,self,manager.get(),13);
        bool joined=state.Joined(services,self,manager.get());
        bool launched=state.Launch(services);
        Case::Result(joined,launched,state.state,state.progress,state.rankedValue,
                     U(stats->Integer(0xad)),U(stats->Integer(0xae)),stats->Float(0xaf),
                     U(stats->Integer(0xb0)),U(stats->Integer(0xb1)));
        link.reset();
        Check(!services.readGame(game));
    }
};
} // namespace steammatch
int main(int argc,char** argv) {
    Moho::SteamProfileServices provider;
    provider.enabled=[] { return true; };
    provider.store=[] { std::printf(" store");return true; };
    Moho::SteamPlayerStats stats(provider);
    stats.OnReceived(0,1);
    steammatch::stats=&stats;
    steammatch::CheckOwner();
    return steammatch::Run<steammatch::Native>(argc,argv);
}
