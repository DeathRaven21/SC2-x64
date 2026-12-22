#include "ai_brain_lua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SimCoreLua.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/Unit.h"
#include "simcorelua_fixture.h"

namespace simcore {
using namespace Moho;
struct Native {
    ScriptState vm;
    Sim sim;
    EntityDB db;
    Unit unit,second;
    Entity prop;
    LuaInitGroups groups;
    SimCoreLuaBindings bindings{groups,&sim};
    U ids[4]{};
    Native() {
        auto* L=sim.mLua=vm.Get();
        sim.mEntities=&db;
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        Run(init);
        for (U i=0;i<4;++i) {
            U prefix=i==1 ? 0x20000000:i==2 ? 0x300000:0x100000;
            ids[i]=db.Allocate(prefix).value;
            if (i==2) continue;
            auto& e=i==1 ? prop:static_cast<Entity&>(i==0 ? unit:second);
            Check(e.CScriptObject::Attach(aibrain64::Global(L,i==0 ? "unit":i==1 ? "prop":"second")));
            e.mConstant.mEntity.value=ids[i];
            db.Bind({ids[i]},e);
        }
        // Discard the initial LuaRefMetatable registry miss from Attach.
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
    }
    ~Native() { for (auto id:ids) db.Release({id}); }
    void Run(const std::string& text) { aibrain64::Run(vm,text); }
    void Start(Sample x) {
        auto& players=SIM_Control(sim).players;
        players.clear();
        for (U j=0;j<3;++j) players.push_back({x.Source(j),x.Pauses(j)});
        sim.mConsole.mSender=x.Sender();
        sim.mConsole.mCheatsEnabled=x.Cheats();
        sim.mOthersEjected=x.Ended();
        sim.mStopped=x.Stopped();
        sim.mPausedBy=x.Paused();
        Check(!lua_gettop(vm.Get()));
        auto& selection=SIM_Control(sim).mSelection;
        selection=BVIntSet{};
        x.Select(ids,[&](U id) { selection.Add(id); });
        Run(x.Probe(ids));
        Run("assert(select('#',CheatsEnabled())==1)");
        std::printf("%s ",aibrain64::Result(vm).c_str());
    }
    void Trace() {
        Show(U(sim.mPausedBy));
        for (auto& p:SIM_Control(sim).players) Show(U(p.pauses));
    }
    void Finish() {
        Run("print('standalone %%')");
        Run("SimRequestPause()");
        Trace();
        Run("SimResume()");
        Trace();
        for (auto id:sim.mConsole.mRequesters) Show(id);
        for (auto& text:sim.mConsole.mMessages) Message(text.c_str());
        sim.mConsole.mMessages.clear();
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        Show(lua_gettop(vm.Get()));
    }
};
} // namespace simcore

int main(int argc,char** argv) {
    return simcore::Cases<simcore::Native>(argc,argv);
}
