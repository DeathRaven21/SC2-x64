#include "ai_brain_lua.h"
#include "../src/moho/CommandUnits.h"
#include "../src/moho/ScenarioLua.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "gpg/Time.h"
#include "simchunk_fixture.h"

namespace simchunk {
using namespace Moho;
static void Capture(const ConsoleArgs& args) {
    for (auto& arg:args) Message(arg.c_str());
}
struct Native {
    ScriptState vm;
    Sim sim;
    Unit unit;
    STIMap map{48,32};
    LuaInitGroups groups;
    ScenarioLuaBindings bindings{groups,&sim};
    CConFunc capture{Console::Get(),"Probe89","",Capture};
    Native() {
        SIM_RegisterVariables();
        auto* cmd=CSimConCommand::Find("SimLua");
        Check(cmd && !cmd->mUnrestricted && !cmd->AsVariable());
        sim.mMap=&map;
        auto* L=sim.mLua=vm.Get();
        for (auto* f=groups.sim.First();f;f=f->Next())
            for (auto* name:forms) if (!std::strcmp(name,f->Name()))
                std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        for (auto* name:players) sim.mConsole.mNames.emplace_back(name);
        aibrain64::Run(vm,init);
        Check(unit.CScriptObject::Attach(aibrain64::Global(L,"unit")));
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        gpg::time::gFrequency=10000000;
        gpg::time::gSecondsPerTick=1e-7f;
    }
    void Run(Trial x) {
        auto* L=sim.mLua;
        auto& c=sim.mConsole;
        c.mSender=x.Sender();
        c.mCheatsEnabled=x.Cheats();
        sim.mTick=int(x.Tick());
        // Set the last reading ahead of QPC to exercise the monotonic step.
        gpg::time::gLastTicks=x.Clock();
        aibrain64::Run(vm,start);
        for (auto* name:{"tick","elapsed"}) {
            lua_getglobal(L,name);
            Check(lua_type(L,-1)==LUA_TNUMBER);
            Show(floats::Bits(lua_tonumber(L,-1)));
            lua_pop(L,1);
        }
        aibrain64::Run(vm,"assert(GetGameTick()==tick)");
        aibrain64::Run(vm,"SimConExecute('Probe89')");
        CommandUnits selected;
        if (x.Selected()) selected.Insert(&unit);
        SIM_ExecuteCommand(sim,x.Command(),{nullptr,nullptr,&selected});
        SIM_ExecuteCommand(sim,x.Debug());
        floats::Print(map.PlayableArea());
        aibrain64::Run(vm,finish);
        std::printf("%s ",aibrain64::Result(vm).c_str());
        for (auto id:c.mRequesters) Show(id);
        for (auto& message:c.mMessages) Message(message.c_str());
        c.mMessages.clear();
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        Show(lua_gettop(L));
    }
};
} // namespace simchunk

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return simchunk::Cases<simchunk::Native>(argc,argv);
}
