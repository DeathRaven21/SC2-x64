#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "ClientManager.h"
#include "GameRules.h"
#include "GSMScoreServices.h"
#include "MatchmakingInbox.h"
#include "UIDialog.h"
#include "UserFrame.h"
#include "UserPrefs.h"
#include "scgamedisconnect_fixture.h"

namespace scgamedisconnect {
using namespace Moho;
struct Native final : IMessageReceiver {
    struct Clients final : CClientManagerImpl {
        Clients():CClientManagerImpl(1,1,false) {}
        void EjectOthers() override { scgamedisconnect::Eject(); }
    } clients;
    CMarshaller sink{clients};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        void UpdateState(lua_State*) override { std::abort(); }
    } rules;
    UserArmy army;
    std::unique_ptr<UserFrameReceiver> world;
    CUserPrefs prefs;
    MatchmakingInbox inbox;
    U beat=0;
    Native() {
        clients.AddLocal("local",0,1,0);
        clients.Register(0,31,*this);
        orders.rules=&rules;
        world=std::make_unique<UserFrameReceiver>(orders,128,128);
        prefs.save=[](const auto&) { Save(); };
        gpg::time::gFrequency=1024;
        gpg::time::gSecondsPerTick=1.f/1024;
    }
    void Receive(CMessage& message,CMessageDispatcher&) override {
        if (message.Type()==0x1d) Stop();
        if (message.Type()==6) Quit();
    }
    void Dispatch() {
        sink.Advance(1);
        clients.DispatchBeat(++beat);
    }
    void Step(Trial t) {
        SCGameSessionHost host;
        host.ticks=Clock;
        host.toggleDialog=Toggle;
        host.dialog=[](const DialogRequest& r) {
            Check(!r.labels[1] && !r.labels[2] && !r.callbacks[0] && !r.callbacks[1] &&
                  !r.callbacks[2] && !r.tutorial);
            Prompt(r.text,r.labels[0],r.waiting,r.pause);
        };
        prefs.SetLocation("fixture",t.File()?"in-memory":"");
        if (t.Prefs()) host.preferences=&prefs;
        auto services=host.services=std::make_shared<SCGameSessionServices>();
        services->localize=Label;
        services->summaryVisible=t.Summary();
        services->showSummary=[&] { Dispatch();Summary(); };
        services->world=world.get();
        services->driver=t.Driver()?&driver:nullptr;
        services->inbox=&inbox;
        services->shutdownVoice=Voice;
        services->afterSave=Followup;
        view.army=U(t.Focus());
        world->Player().armies={nullptr,nullptr};
        if (t.Army() && t.Focus()>=0) world->Player().armies[t.Focus()]=&army;
        auto manager=SCGameSessionManager::Create(host);
        GameSessionManager& s=*manager;
        GSMGameData game;
        game.mUnknown1A0=3;
        game.mUnknown1A5=t.Ranked();
        game.mUnknown1B6=t.Lost();
        GSMPlayerData local;
        local.mUnknown10=1;
        local.mUnknown2B=t.Observer();
        s.Host(game,local);
        auto dump=[&] {
            Flags(manager->DisconnectShown(),manager->Dismissed(),manager->LastTicks());
        };
        s.DisconnectDetected();
        s.DisconnectDetected();
        dump();
        ticks+=10;
        s.DisconnectDismissed();
        dump();
        ticks+=t.Elapsed();
        s.DisconnectDetected();
        dump();
        if (t.Clear()) s.DisconnectCleared();
        s.DisconnectQuit();
        Dispatch();
        dump();
        services->summaryVisible=false;
        s.DisconnectDetected();
        s.DisconnectCleared();
        s.DisconnectCleared();
        dump();
        if (t.Countdown()) manager->BeginCountdown();
        inbox.pending=false;
        inbox.result.value=131;
        inbox.result.game.mUnknownC0=51;
        s.DefaultHook6C();
        State(manager->Launching(),manager->Countdown());
        Result(inbox.pending,inbox.result.value,inbox.result.game.mUnknownC0,
               inbox.result.game.mUnitCap,inbox.result.players.empty());
        for (U j=0;j<4;++j) s.SyncPlayerStats(t.Repeat(j),GSMScoreServices{});
    }
};
} // namespace scgamedisconnect
int main(int argc,char** argv) { return scgamedisconnect::Run<scgamedisconnect::Native>(argc,argv); }
