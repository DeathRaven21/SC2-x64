#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "Message.h"
#include "ScriptState.h"
#include "UIDialog.h"
#include "scgameremoval_fixture.h"

namespace scgameremoval {
using namespace Moho;
struct Native {
    ScriptState vm;
    Native() { Check(!vm.Run(script,"@fixture")); }
    void Step(Trial t) {
        SCGameSessionHost host;
        host.ticks=Ticks;
        host.lua=vm.Get();
        host.toggleDialog=Toggle;
        host.dialog=[](const DialogRequest& r) {
            Check(!r.labels[1] && !r.labels[2] && !r.callbacks[0] && !r.callbacks[1] &&
                  !r.callbacks[2] && !r.tutorial);
            Prompt(r.text,r.labels[0],r.waiting,r.pause);
        };
        auto services=host.services=std::make_shared<SCGameSessionServices>();
        services->localize=Lookup;
        services->summaryVisible=t.Summary();
        services->summaryLine=Line;
        if (t.Notice()) services->notice=Lost;
        auto manager=SCGameSessionManager::Create(host);
        GameSessionManager& s=*manager;
        GSMGameData game;
        game.mUnknown1A0=3;
        game.mUnknownD1=t.Multi();
        game.mUnknown1B4=t.Final();
        game.mUnknown25=1+t.Human();
        for (U j=0;j<2;++j) {
            auto& p=game.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(j);
            p.mUnknown28=Byte(j);
            p.mUnknown2A=!j || t.Human();
            p.mUnknown2B=j && t.Observer();
            p.mUnknown2E=true;
            p.mUnknown40=t.Name(j);
        }
        auto local=game.mPlayers.begin()->second;
        if (t.Active()) s.Host(game,local);
        s.NotifyJoin(true,0,game,local);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        auto link=transport->connection=std::make_shared<GSMConnection>();
        s.SetTransport(transport);
        if (t.Match()) Check(s.StartHostedGame(0));
        else Check(link->Attach(&s));
        if (t.PhaseOne()) Check(link->Start(game,0));
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->recipients[72]=[](const CMessage& msg) { Packet(msg.Type()); };
        link->SetLobby(lobby);
        Check(s.AddListener(4,[](const auto& e) { Removed(e.player->mUnknown10,e.value);return true; }));
        auto dump=[&] {
            auto g=s.CopyGame();
            Flags(manager->Launching(),manager->Countdown(),g->mUnknown1B4,g->mUnknown1B6,
                  services->disconnectedPlayer,U(g->mPlayers.size()),g->mUnknown25);
        };
        if (t.Countdown()) manager->BeginCountdown();
        if (t.Pending()) s.PendingPlayer(t.Missing()?0:t.Target());
        dump();
        U reason=t.Reason();
        bool ok=s.HandleRemoval(*s.FindPlayer(t.Leaving()),reason);
        Result(ok,reason);
        dump();
    }
};
} // namespace scgameremoval
int main(int argc,char** argv) { return scgameremoval::Run<scgameremoval::Native>(argc,argv); }
