#include "WldSessionLua.h"
#include "SessionLaunch.h"
#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "GameRules.h"
#include "ScriptState.h"
#include "SimSaveDriver.h"
#include "UserWorldInput.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "wldstatus_fixture.h"
extern "C" {
#include <lua.h>
}

namespace wldstatus {
using namespace Moho;
static std::int64_t Clock() { return 3072; }
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native final : CClientManagerImpl {
    CMarshaller send{*this};
    CSimDriver driver{send,Clock};
    Sim sim;
    SimSaveDriver local{driver,sim,Clock};
    UserCommandDB db{0};
    Rules rules;
    ScriptState vm;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices placement;
    UserUnit control;
    UserWorldInput input{world,placement,control};
    UserFrameServices services;
    std::unique_ptr<UserFrameReceiver> frames;
    SessionRestartData start;
    LuaObject scenario;
    SessionPhase phase;
    SessionLaunchQueue launches{phase};
    WldSessionLua host{phase,launches};
    LuaInitGroups groups;
    WldSessionBindings forms{groups,host};
    U signals=0;

    void Broadcast(const CMessage& msg) override { Packet(msg.Data(),msg.Size()); }
    void EjectOthers() override { wldstatus::Eject(); }
    explicit Native(Case p) : CClientManagerImpl(0,0,false) {
        orders.rules=&rules;
        frames=std::make_unique<UserFrameReceiver>(orders,64,64);
        frames->services=&services;
        services.uiHidden=p.Current();
        frames->stopped=p.Over();
        view.session=p.Session()?&driver:nullptr;
        driver.mBeat=p.Beat();
        driver.mEpoch=57;
        driver.mSignal=[this] { ++signals; };
        input.pad.firstBlock=p.Current();
        input.pad.secondActive=p.Pending();
        input.pad.secondBlock=p.Requested();
        input.pad.thirdActive=p.Local();
        input.pad.thirdBlock=p.Held();
        if (p.Held()) local.Hold();
        input.pause.depth=int(p.Depth());
        input.pause.beat=p.Initial();
        input.pause.blocked=p.Blocked();
        input.pause.localDriver=&local;
        if (p.Events()) {
            host.clearMenus=Clear;
            host.blockPause=[p] { return Blocks(p); };
        }
        if (p.Restart()) start.info=std::make_shared<LaunchInfoNew>();
        if (p.Manager()) {
            start.manager=std::make_shared<GameSessionManager>();
            auto t=std::make_shared<GameSessionManager::Transport>();
            t->connection=std::make_shared<GSMConnection>();
            Check(t->connection->Attach(start.manager.get()));
            t->connection->close=[](bool flag) { Check(!flag); Disconnect(); };
            start.manager->SetTransport(t);
        }
        start.localIndex=p.Index();
        start.createReplay=p.Recording();
        start.replay=p.Local();
        start.restrictSpeed=p.Blocked();
        for (U j=0;j<p.Count();++j) start.sources.push_back({19+j,p.Name(j),0});
        host.current=[this,p] {
            return WldSessionLua::View{this,p.Session(),p.Local(),false,p.Blocked(),
                                       &orders,&start,&scenario,p.Observe()};
        };
        if (p.i&2) host.Register(vm.Get());
        else groups.user.Apply(vm.Get());
        Check(!vm.Run("seed={map='frozen'} mark=true","@fixture"));
        lua_getglobal(vm.Get(),"seed");
        scenario=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
    }
    void Execute(const std::string& code) {
        if (!vm.Run(code,"@fixture") && !lua_gettop(vm.Get())) return;
        std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
        std::abort();
    }
    void Test(Case p) {
        Check(host.Current().present==p.Session());
        Check(host.PauseBlocked()==(p.Events() && p.Menu()));
        host.ClearMenus();
        Execute(p.Script());
        lua_getglobal(vm.Get(),"result");
        Report(lua_tostring(vm.Get(),-1),frames->UIHidden());
        lua_pop(vm.Get(),1);
        Execute("DeactivateUI(true) SessionRequestPause() SessionEndGame()");
        if (start.manager) Check(start.manager->SessionState()==3);
        std::printf(" %u",U(frames->UIHidden()));
        auto& pad=input.pad;
        State(input.pause.depth,pad.firstBlock,pad.secondActive,pad.secondBlock,pad.thirdBlock,
              input.pause.beat,pad.BlocksCancel(),local.LastRelease(),driver.mPendingSince,signals);
        if (p.Session() && p.i==1) {
            ScriptState menu;
            host.Register(menu.Get());
            Check(!menu.Run("assert(SessionGetScenarioInfo().map=='frozen')","@menu"));
        }
    }
};
} // namespace wldstatus
int main(int argc,char** argv) { return wldstatus::Run<wldstatus::Native>(argc,argv); }
