#include "platoon_action_lua.h"
#include "../src/moho/PlatoonOrderLua.h"
#include "platoon_ability_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/PlatoonAbility.h"

namespace pability {
using namespace Moho;
struct Driver : Native,IAiCommandILDispatch {
    CUnitCommandIL urgent[N];
    RAbilityBlueprint ability{"ability",&catalog};
    RAbilityBlueprint other{"other",&catalog};
    void Wake() override { ++wakes; }
    void DetachAll() override { std::abort(); }
    explicit Driver(Scenario s) : Native(s.Seed()) {
        sim.mTick=s.Tick();
        other.mResourceId.mName="other";
        ability.mResourceId.mName=s.Id();
        ability.mCommandType=s.Toggle()?EACT_Toggle:EACT_Immediate;
        ability.mActivationRetriggerDelay=.5f;
        ability.mCooldown=1.f;
        for (int i=0;i<s.Members();++i) {
            auto& u=units[i];
            u.mVariable.mUnknown115=s.Dead(i);
            u.mUnitVariable.mAbilities.resize(2);
            auto& info=u.mUnitVariable.mAbilities[1];
            u.mUnitVariable.mAbilities[0].mBlueprint=&other;
            info.mBlueprint=s.Missing(i)?&other:&ability;
            info.mActivationTick=s.Activation(i);
            info.mCooldownTick=s.Cooldown(i);
            info.mState=EAbilityStateType(s.State(i));
            info.mEnabled=s.Enabled(i);
            if (s.HasQueue(i)) u.mCommandIL=urgent+i;
            urgent[i].mUnit=&u;
            u.mDispatchIL=this;
            platoon.Assign(u,ESquadClass(i+1));
        }
    }
    void Issue(int op,Scenario s) {
        auto p=s.Goal();
        gpg::Vector3 pos{p.x,p.y,p.z};
        CUnitCommandList result;
        if (!op) result=PlatoonAbility(platoon,s.Id());
        else if (op==1) {
            SCommandTarget target;
            switch (s.Kind()) {
            case 0: target=SCommandTarget(pos); break;
            case 1: target=SCommandTarget(&units[N-1]); break;
            case 2: target.mType=STITARGET_Entity; break;
            }
            result=PlatoonAbility(platoon,s.Id(),target);
        } else if (op==2) result=PlatoonAbility(platoon,s.Id(),pos);
        else {
            for (int i=0;i<s.Members();++i) units[i].mUnitVariable.mAbilities[1].mActivated=s.Active(i);
            result=PlatoonToggleAbility(platoon,s.Id(),op==4);
        }
        Value(result.size());
        Trace(result.empty()?nullptr:result.front().Get());
        if (!result.empty()) Check(!result.front().Get());
    }
    void IssueScript(int op,Scenario s) {
        platoonactions64::Script<PlatoonOrderLuaBindings> script(*this);
        if (op>=3)
            for (int i=0;i<s.Members();++i) units[i].mUnitVariable.mAbilities[1].mActivated=s.Active(i);
        script.Run(ScriptCall(op,s));
        CUnitCommand* c=nullptr;
        for (auto& q:urgent) if (!q.mCommands.empty()) c=q.mCommands[0].Get();
        Trace(c);
    }
    void Trace(CUnitCommand* c) {
        Value(wakes);Value(db.mCommands.size());
        for (auto& q:urgent) {
            Value(q.mCommands.size());
            if (!q.mCommands.empty()) Check(q.mCommands[0].Get()==c);
        }
        if (c) {
            Value(c->mConstant.mId);Value(c->mVariable.mType);
            auto& target=c->mVariable.mTarget;
            Value(target.mType);Value(target.mEntity.value);
            for (auto f:{target.mPosition.x,target.mPosition.y,target.mPosition.z}) Value(Bits(f));
            for (auto* entity:c->mUnits.mMembers) Value(entity->mConstant.mEntity.value);
            Check(c->mData.Push());
            lua_getfield(game.L,-1,"AbilityId");
            Check(lua_type(game.L,-1)==LUA_TSTRING);
            std::printf("%s ",lua_tostring(game.L,-1));
            lua_pop(game.L,2);
            delete c;
        }
        Check(!lua_gettop(game.L) && db.mCommands.empty());
    }
};
} // namespace pability
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    platoonactions64::Script<Moho::PlatoonOrderLuaBindings>::Describe();
    return pability::Cases<pability::Driver>(argc>1?std::atoi(argv[1]):768);
}
