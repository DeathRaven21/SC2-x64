#include "ClientManager.h"
#include "GameRules.h"
#include "ScriptState.h"
#include "SessionLaunch.h"
#include "ThreadDispatch.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "UserWorldInput.h"
#include "WldSessionConsole.h"
#include "wldcontrols_fixture.h"
extern "C" {
#include <lua.h>
}

namespace wldcontrols {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage& m) override { Packet(m.Data(),m.Size()); }
    int GameSpeed() const override { return mGameSpeed; }
    void RequestGameSpeed(int speed) override { Rate(speed); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Manager clients;
    CMarshaller send{clients};
    CSimDriver driver{send};
    UserCommandDB db{0};
    ScriptState vm;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    SSTIArmyVariableData army;
    SessionRestartData launch;
    UserFrameServices host;
    std::unique_ptr<UserFrameReceiver> frames;
    UserUnit control;
    WorldOrderServices services;
    UserWorldView world{orders};
    UserWorldInput input{world,services,control};
    Console registry;
    std::unique_ptr<WldSessionConsole> commands;
    std::unique_ptr<WldViewCommands> controls;
    Native() {
        Check(!vm.Run(translate,"@fixture"));
        view.lua=vm.Get();
        orders.rules=&rules;
        frames=std::make_unique<UserFrameReceiver>(orders,64,64);
        frames->services=&host;
        host.start=&launch;
        host.placement=&services;
        driver.mPendingSince=1;
        Check(registry.Complete("WLD_").empty());
        commands=std::make_unique<WldSessionConsole>(registry,view);
        Check(registry.Complete("WLD_").size()==6);
        controls=std::make_unique<WldViewCommands>(registry,view);
        Check(registry.Complete("WLD_").size()==8);
    }
    ~Native() {
        controls.reset();
        commands.reset();
        Check(!registry.Find("SkipUIChecks"));
        Check(registry.Complete("WLD_").empty());
        view.world=&input;
    }
    void Describe(const char* name) {
        auto* cmd=registry.Find(name);
        Check(cmd && Console::Get().Find(name));
        Text(cmd->Name());Text(cmd->Help());
    }
    void Test(Case q) {
        view.session=q.Driver()?&driver:nullptr;
        view.army=U(q.Focus());
        view.world=q.World()?&input:nullptr;
        view.frames=q.World() && !q.Active() && q.i%2 ? frames.get():nullptr;
        orders.armies.assign(2,q.Active()?&army:nullptr);
        clients.mGameSpeed=q.Speed();
        launch.replay=input.pad.thirdActive=q.Replay();
        launch.restrictSpeed=input.pause.blocked=q.Restricted();
        if (q.Index()>=6) {
            view.frames=q.World()?frames.get():nullptr;
            if (q.i&1) view.world=nullptr; // No input device attached.
            services.checkPlacement=q.i&2;
            frames->fraction=0.375f;
            frames->tick=197;
        }
        registry.Execute(q.Command().c_str());
        if (q.Index()>=6) {
            Check(frames->tick==197);
            View(frames->fraction,services.checkPlacement);
        }
        Check(!lua_gettop(vm.Get()));
    }
};
struct Capture final : IConOutputHandler {
    void Output(const char* text) override { Text(text); }
};
} // namespace wldcontrols
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    wldcontrols::Capture output;
    Moho::AddConsoleOutputHandler(output);
    return wldcontrols::Run<wldcontrols::Native>(argc,argv);
}
