#include "gamelightfx_native.h"
#include "lightfxlua_fixture.h"
#include "GameLightFxLua.h"
#include "UserLuaConsole.h"
#include "ScrDiskWatcher.h"
#include "ThreadDispatch.h"

namespace gamelightfx {
using namespace Moho;
// A simulation can outlive the user state that was active at the last call.
void FollowPlayer() {
    ScriptState sim;
    GameLightFxBindings::RegisterSim(sim.Get());
    auto eval=[&](const char* source) {
        Check(!sim.Run(source,"@sim-lightfx") && !lua_gettop(sim.Get()));
    };
    eval("start=LightFxStartSequence enable=LightFxEnable start('flash')");
    Check(!UserLuaConsole::Current().Initialized());
    {
        CDiskWatchHost watch;
        GameLightFxHost host;
        host.open=[] { return true; };
        host.initialize=[] { return 0; };
        UserLuaState user(&watch,host);
        UserLuaConsole::Scope scope(user);
        Check(!user.VM().Run(setup,"@lightfx"));
        eval("enable(1) start('flash')");
        auto& fx=user.Lighting();
        Check(fx.Enabled() && fx.Playback().active && fx.Playback().steps.size()==1);
        Check(!user.VM().Run("assert(calls==1)","@lightfx"));
        {
            UserLuaState other(&watch);
            UserLuaConsole::Scope nested(other);
            eval("start('once') enable(0)");
            Check(!other.Initialized() && fx.Enabled() && fx.Playback().steps.size()==1);
        }
        eval("start('once')");
        Check(fx.Playback().steps.size()==2);
        eval("enable(0)");
        Check(!fx.Enabled());
    }
    eval("start('flash')");
    Check(!UserLuaConsole::Current().Initialized() && !ScrDiskWatcherTask::InstanceCount());
}

struct UserVM {
    Capture capture;
    CDiskWatchHost watch;
    UserLuaState state{&watch,{Disabled,Open,Initialize,Release,Reset,Update,Close,Light}};
    UserLuaConsole::Scope scope{state};
    GameLightFx& fx=state.Lighting();
    UserVM() {
        Check(!state.Initialized() && state.groups.user.First()==nullptr);
        U forms=0;
        for (auto* p=state.groups.core.First();p;p=p->Next()) {
            std::printf("%s %s %s\n",p->Name(),p->Category(),p->Help());
            ++forms;
        }
        Check(forms==2);
        auto& vm=state.VM();
        Check(!vm.Run(setup,"@lightfx") && !state.Initialized() && watch.Empty());
        Check(state.Get()==vm.Get() && state.Initialized() && !watch.Empty());
        Check(state.groups.core.Initialized() && state.groups.user.Initialized());
        // Closing a nested state must leave this owner and its callbacks alone.
        {
            UserLuaState other(&watch);
            UserLuaConsole::Scope nested(other);
            Check(UserLuaConsole::Current().Get()==other.Get() && &other.Lighting()!=&fx);
            Check(!other.VM().Run("assert(LightFxEnable and LightFxStartSequence)","@other"));
        }
        Check(ScrDiskWatcherTask::InstanceCount()==1);
    }
    void Eval(const char* code) {
        Check(UserLuaConsole::Current().Get()==state.VM().Get());
        Check(!state.VM().Run(code,"@lightfx") && !lua_gettop(state.Get()));
    }
    void Tick(float elapsed) { fx.Tick(elapsed); }
    void Default(U color) { fx.SetDefaultColor(color); }
    void Dump(bool) {
        auto s=fx.Playback();
        State(fx.Enabled(),fx.CurrentColor(),fx.DefaultColor(),s.loops,s.active,
              s.index,Bits(s.remaining),s.completed,U(s.steps.size()));
    }
};
} // namespace gamelightfx

int main(int argc,char** argv) {
    using namespace gamelightfx;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    {
        Moho::ScriptState vm;
        Moho::GameLightFx fx;
        Moho::GameLightFxBindings::Register(vm.Get(),fx);
        Check(!vm.Run("assert(LightFxEnable and LightFxStartSequence)","@direct"));
    }
    FollowPlayer();
    int result=Commands<UserVM>(argc,argv);
    Check(!Moho::ScrDiskWatcherTask::InstanceCount());
    return result;
}
