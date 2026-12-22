#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "ScriptState.h"
#include "SessionLaunch.h"
#include "UIDialog.h"
#include "UserFrameServices.h"
#include "GSMConnection.h"
#include "Message.h"
#include "scgametick_fixture.h"

namespace scgametick {
using namespace Moho;
struct Native {
    ScriptState vm;
    Native() { Check(!vm.Run(setup,"@launch")); }
    void Step(Trial t) {
        SessionRestartData start;
        start.localIndex=t.Local();
        UserFrameServices frames;
        frames.start=&start;
        SCGameSessionHost host;
        host.ticks=Ticks;
        host.lua=vm.Get();
        host.dialogVisible=[] { return visible; };
        host.toggleDialog=Toggle;
        host.dialog=[](const DialogRequest& r) { Show(r.text,r.waiting,r.pause); };
        auto services=host.services=std::make_shared<SCGameSessionServices>();
        if (t.World()) services->frames=&frames;
        services->localize=Label;
        if (t.Inbox()) services->notice=Notice;
        services->challenge=Challenge;
        auto manager=SCGameSessionManager::Create(host);
        GameSessionManager& s=*manager;

        GSMGameData game;
        game.mUnknown40=t.Owner();
        game.mUnknownD1=t.Auto();
        game.mUnknown19C=t.Auto();
        game.mUnknown1A0=t.Fast()?3:2;
        game.mUnknown1B4=t.Pending();
        game.mUnknown24=Byte(t.Count()+!t.Full());
        game.mUnknown80=Byte(t.Count());
        for (unsigned i=0;i<t.Count();++i) {
            auto& p=game.mPlayers.emplace(Byte(i),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(i);
            p.mUnknown2A=true;
            p.mUnknown2D=t.Ready();
            p.mUnknown2E=t.Done();
            p.mUnknown30=t.Source(i);
            p.mUnknown40=t.Name(i);
            p.mId=t.Account(i);
        }
        auto local=game.mPlayers.begin()->second;
        if (t.Host()) s.Host(game,local);
        s.UpdateGame(game);
        if (t.Lobby()) s.NotifyJoin(true,0,game,local);
        auto link=std::make_shared<GSMConnection>();
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        if (t.Extra() && !t.MissingRow()) {
            auto& row=lobby->connections[t.Id(1)];
            if (!t.MissingLink()) row.insert(t.Id(0));
        }
        lobby->recipients[t.Id(0)]=[](const CMessage& m) { std::printf(" sent%u",U(m.Type())); };
        link->SetLobby(lobby);
        if (t.Attached()) Check(link->Attach(&s));
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->publish=[](const auto&) { std::printf(" publish"); };
        transport->startMatch=[](auto&) { std::printf(" start");return true; };
        s.SetTransport(transport);
        if (t.Begin()) manager->BeginCountdown();
        for (unsigned j=0;j<4;++j) {
            auto& r=frames.request;
            r={int(t.Step(j)),t.Source(0),t.i+j,t.Target()};
            if (t.World()) {
                if (r.state==4) s.DefaultHook70(r);
                if (r.state==6 || r.state==7) s.DefaultHook74(r);
            }
            s.SessionUpdate(t.Seconds(j));
            auto out=s.CopyGame();
            Dump(manager->Launching(),manager->Countdown(),out->mUnknown1B4,manager->BetTime(),
                 out->mUnknownC0,link->Phase());
        }
    }
};
} // namespace scgametick
int main(int argc,char** argv) { return scgametick::Run<scgametick::Native>(argc,argv); }
