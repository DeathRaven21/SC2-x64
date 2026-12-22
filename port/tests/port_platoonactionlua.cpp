#include "platoon_action_lua.h"
#include "platoonactionlua_fixture.h"
#include "../src/moho/PlatoonActionLua.h"

namespace platoonactions {
using namespace Moho;
struct Driver : porder::Native {
    platoonactions64::Script<PlatoonActionLuaBindings> script{*this};
    explicit Driver(Scenario s) : Native(s.Seed()) {
        for (int i=0;i<s.Size();++i) {
            auto& u=units[i];
            u.mVariable.mUnknown115=s.Dead(i);
            u.mUnitVariable.mMovement=RULEUMT_Air;
            auto& a=u.GetAttributes();
            a.mCommandCaps=ERuleBPUnitCommandCaps(s.Allows(i)?-1:0);
            a.mValues[27]=a.mValues[28]=s.Range(i);
            platoon.Assign(u,ESquadClass(s.Squad(i)));
        }
        units[N-1].mArmy=&game.enemy;
        for (auto& q:queues) q.ResetDirty();
    }
    void Trace() {
        for (auto& q:queues) { Value(q.mType);Value(q.Dirty()); }
        for (auto& actor:units) Value(actor.mPlatoon==&platoon);
    }
};
} // namespace platoonactions

int main(int argc,char** argv) {
    platoonactions64::Script<Moho::PlatoonActionLuaBindings>::Describe();
    return platoonactions::Cases<platoonactions::Driver>(argc,argv);
}
