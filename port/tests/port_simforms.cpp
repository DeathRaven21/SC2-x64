#include "rule_categories.h"
#include "simforms_fixture.h"
#include "ai_brain_lua.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/SimDataBindings.h"
#include "../src/moho/SimulationControl.h"

namespace simforms {
using namespace aibrain64;
struct Native {
    rulecategories::Fixture f;
    Sim sim;
    LuaInitGroups groups;
    CategoryLuaBindings categories{groups};
    SimDataForms forms{groups,&sim};
    Entity actor;
    void Play(Case q) {
        auto* L=f.vm.Get();
        if (!q.n) for (auto* fn=groups.sim.First();fn;fn=fn->Next())
            std::printf("%s [%s] [%s]\n",fn->Name(),fn->Category(),fn->Help());
        sim.mRules=&f.rules;actor.mSim=&sim;
        groups.core.Apply(L);
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(EntityMethods().Get(L).Push());lua_setglobal(L,"methods");
        Run(f.vm,q.Script());
        Check(actor.CScriptObject::Attach(Global(L,"actor")));
        auto& pos=actor.mVariable.mTransform28.position;
        U data[]{q.Bits(0),q.Bits(1),q.Bits(2)};
        std::memcpy(&pos,data,sizeof data);
        Run(f.vm,q.Shake());
        std::printf("%s",Result(f.vm).c_str());
        auto& events=SIM_Control(sim).mCameraShakes;
        Show(U(events.size()));
        for (auto& e:events) {
            U words[7];
            std::memcpy(words,&e,sizeof words);
            for (auto x:words) Show(x);
        }
    }
};
} // namespace simforms
int main(int argc,char** argv) { return simforms::Cases<simforms::Native>(argc,argv); }
