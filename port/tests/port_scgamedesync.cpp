#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "GSMCallbacks.h"
#include "SessionExit.h"
#include "UIDialog.h"
#include "scgame_local_driver.h"
#include "scgamedesync_fixture.h"
#include <utility>

namespace scgamedesync {
using namespace Moho;
struct Native final : scgamedisconnect::LocalDriver {
    Native() { clients.beforeEject=[this] { Dispatch(); }; }
    void Step(Trial t) {
        SessionPhase phase;
        SessionExit exit(phase);
        SimFrame frame;
        frame.mFocusArmy=t.Focus();
        frame.mArmyStatsSyncRequested=true;
        if (t.Scores()) frame.mArmyScores[0]={};
        world->Apply(frame);
        view.army=U(t.Focus());
        world->Player().armies={nullptr,nullptr};
        if (t.Army() && t.Focus()>=0) world->Player().armies[t.Focus()]=&army;

        std::function<void()> first;
        SCGameSessionHost host;
        host.ticks=scgamedisconnect::Clock;
        host.dialog=[&](const DialogRequest& r) {
            Dispatch();
            Check(!r.labels[2] && !r.callbacks[1] && !r.callbacks[2] && !r.tutorial);
            Show(r.text,r.labels[0],r.labels[1],bool(r.callbacks[0]),r.waiting,r.pause);
            first=r.callbacks[0];
        };
        auto services=host.services=std::make_shared<SCGameSessionServices>();
        services->sessionExit=&exit;
        services->localize=Label;
        services->summaryVisible=t.Summary();
        services->syncLog=t.SyncLog();
        services->world=t.World()?world.get():nullptr;
        services->driver=t.Driver()?&driver:nullptr;
        services->initializeSummary=[&] { Dispatch();Initialize(); };
        services->populateSummary=Populate;
        services->toggleSummary=[&](bool active) { Activate(active);services->summaryVisible=active; };
        auto manager=SCGameSessionManager::Create(host);
        auto& s=*manager;
        GSMGameData game;
        game.mUnknown1A5=t.Ranked();
        game.mUnknownDD=t.Campaign();
        GSMPlayerData local;
        s.Host(game,local);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        auto link=transport->connection=std::make_shared<GSMConnection>();
        s.SetTransport(transport);
        Check(link->Attach(&s));
        GSMCallbacks routes(link);
        s.DisconnectDismissed();
        auto dump=[&] {
            Dispatch();
            Status(s.Dismissed(),s.CopyGame()->mUnknown1B6,services->summaryVisible,exit.Pending());
        };
        routes.Desync(int(t.i),t.Names());
        dump();
        if (t.Detach()) Check(link->Detach(&s));
        auto quit=std::exchange(first,nullptr);
        if (t.Quit() && quit) quit();
        dump();
        auto ok=std::exchange(first,nullptr);
        if (t.Accept() && ok) ok();
        dump();
        manager.reset();
        // A delayed press may outlive its session.
        bool pending=exit.Pending();
        if (quit) quit();
        if (ok) ok();
        Check(exit.Pending()==pending);
    }
};
} // namespace scgamedesync
int main(int argc,char** argv) { return scgamedesync::Run<scgamedesync::Native>(argc,argv); }
