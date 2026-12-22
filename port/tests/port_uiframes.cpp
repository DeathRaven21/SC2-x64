#include "../src/moho/UIFrameLua.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/MauiFrame.h"
#include "uiframes_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uiframes {
using namespace Moho;
struct Native {
    ScriptState vm,foreign;
    Console registry;
    SimConsoleContext view;
    UIConsole ui{registry,view};
    SessionPhase phase;
    UIFrameLua host{ui,phase};
    LuaInitGroups groups;
    UIFrameLuaBindings bindings{groups,host};
    std::shared_ptr<CMauiFrame> frames[4];
    U checks=0;
    bool ready=false;
    static std::shared_ptr<CMauiFrame> Frame(lua_State* L,const char* name) {
        lua_getglobal(L,name);
        auto frame=std::make_shared<CMauiFrame>(LuaObject(L,-1));
        lua_settop(L,0);
        return frame;
    }
    Native() {
        host.ready=[this] { ++checks; return ready; };
        host.clearFrame=Clear;
        host.exitApplication=Exit;
        host.exitGame=Quit;
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        for (auto* state:{&vm,&foreign}) Check(!state->Run(setup,"@fixture"));
        frames[0]=Frame(vm.Get(),"first");
        frames[1]=Frame(vm.Get(),"second");
        frames[2]=Frame(foreign.Get(),"first");
    }
    void Run(Trial t) {
        if (t.i==1) host.Register(vm.Get());
        checks=0;
        ready=t.Ready();
        phase.phase=t.Phase();
        phase.canRestart=t.Restart();
        ui.frames.resize(t.Count());
        for (U i=0;i<t.Count();++i) ui.frames[i]=frames[t.Slot(i)];
        auto* L=vm.Get();
        Check(!vm.Run(script,"@fixture") && !lua_gettop(L) && !lua_gettop(foreign.Get()));
        lua_getglobal(L,"result");
        std::printf(" %u %d %s\n",checks,phase.phase,lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace uiframes
int main(int argc,char** argv) { return uiframes::Cases<uiframes::Native>(argc,argv); }
