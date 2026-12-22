#include "GSMPlayerScore.h"
#include "steammenus_native.h"
#include "RankedMenu.h"
#include "SteamPlayerStats.h"
#include "steamowner_native.h"
#include "gsmgame_native.h"
#include "steamranked_fixture.h"

namespace steamranked {
using namespace Moho;
inline SteamPlayerStats *ready=nullptr,*waiting=nullptr;
struct Native : Runtime {
    Case& c;
    SteamPlayerStats& stats;
    SteamConnObject conn;
    SteamConnObject::Services Services() {
        auto s=Runtime::Services();
        s.games.allowMultiplayer=[this] { return c.enabled(); };
        s.playerStats=[this] { return c.haveStats()?&stats:nullptr; };
        s.rankedScore=[](const GSMPlayerScore& score,U index) { Case::Recover(index,score.user); };
        s.requestExit=Case::Exit;
        s.match=[this](GameSessionManager* manager,U event,const SteamConnObject::MatchNotice& note) {
            Check(!manager && note.kind==(c.ranked()?2u:1u));
            Case::Match(c.ranked(),event,note.minimum,note.maximum,note.player.c_str(),note.rating);
        };
        return s;
    }
    explicit Native(Case& data):Runtime(data),c(data),stats(c.ready()?*ready:*waiting),conn(Services()) {}
    void Show(bool ok) {
        const auto status=conn.Snapshot();
        const auto game=conn.PendingMatch();
        Case::State(ok,status.state,status.kind,status.progress,status.action,status.ladder,status.faction,
                    status.flag200,status.rating,status.range,U(game.mPlayers.size()),game.mUnknown19C,
                    game.mUnknown1A0,game.mUnknown1A5,game.mUnknown1A8,game.mUnknown1AC);
    }
    void Exercise() {
        GSMGameData game;
        gsmgame::Transfer(game,c.index,false);
        gsmgame::Player(game,0,c.index);
        stats.SetInteger(0xad,c.started());
        stats.SetInteger(0xae,c.finished());
        stats.SetInteger(0xb0,c.prior());
        stats.SetInteger(0xb1,c.rounds());
        for (U field:{101u,175u,178u}) stats.SetFloat(field,c.score(field));
        RankedRequest request{int(c.mode()),int(c.faction()),c.challenge()};
        auto start=[&] {
            return c.ranked()?conn.StartRanked(game,request):conn.StartQuickMatch(game,request);
        };
        bool ok=start();
        Show(ok);
        if (ok) Check(!start());
        Case::Profile(stats.Integer(0xad),stats.Integer(0xae),stats.Float(101),stats.Float(178));
        if (c.ranked()) conn.StopRanked();
        else conn.StopQuickMatch();
        Show(ok);
    }
};
} // namespace steamranked

int main(int argc,char** argv) {
    Moho::SteamProfileServices provider;
    bool enabled=false;
    provider.enabled=[&] { return enabled; };
    provider.loggedOn=provider.hasUser=provider.hasStats=[] { return true; };
    provider.currentUser=[] { return 123; };
    provider.request=[](auto) { steamranked::Case::Request();return 0; };
    provider.store=steamranked::Case::Store;
    Moho::SteamPlayerStats ready(provider),waiting(provider);
    ready.OnReceived(0,1);
    steamranked::ready=&ready;
    steamranked::waiting=&waiting;
    enabled=true;
    steammenus::CheckRoutes(ready);
    return steamranked::Run<steamranked::Native>(argc,argv);
}
