#include "build_progress.h"
#include "propmaterial_fixture.h"
#include "../src/moho/Prop.h"

namespace materialprop {
struct World : Native {
    Prop wreck{&sim};
    explicit World(const Trial& q):Native(q) {
        Check(!vm.Run(callbacks,"@materialize"));
        lua_getglobal(L,"wreck");
        Check(wreck.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        for (Entity* e:{static_cast<Entity*>(&wreck),static_cast<Entity*>(&actor)}) {
            e->mVariable.mUnknown64=q.Current();
            e->mVariable.mUnknown1C[0]=q.HP();e->mVariable.mUnknown1C[1]=q.Max();
        }
    }
    void Step(const Trial& q) {
        Show(Bits(actor.AdjustProgress(q.Step())));
        Show(Bits(actor.mVariable.mUnknown64));
        Show(Bits(wreck.Materialize(q.Step())));
        Show(Bits(wreck.mVariable.mUnknown64));
        Show(wreck.mKilled);Show(wreck.mUnknown1A1);
        Show(!sim.mDirty.Empty());Show(U(sim.mDestroyed.size()));
        if (!sim.mDestroyed.empty()) Check(sim.mDestroyed.front()==&wreck);
    }
};
} // namespace materialprop

int main(int argc,char** argv) {
    return materialprop::Cases<materialprop::World>(argc,argv);
}
