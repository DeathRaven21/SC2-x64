#include "../src/moho/ArmyStats.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "experience_fixture.h"
extern "C" {
#include <lua.h>
}

namespace experience {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 12; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { std::abort(); }
};
struct Army : SimArmy {
    CArmyStats data;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { return &data; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Army army;
    Rules rules;
    RUnitBlueprint bp{"victim",&rules};
    std::unique_ptr<RUnitBlueprint> blueprints[count];
    Unit sources[count];
    Entity other{&sim};
    Unit victim{&sim};
    explicit Native(const Sample& q) {
        CScriptObject::Register(L);Check(!vm.Run(script,"@experience"));
        victim.mConstant.mBlueprint=&bp;
        victim.mVariable.mTransform28.position={100,120,134};
        auto& v=bp.mGeneral;
        v.mExperienceType=ERuleBPUnitExperienceType(q.mode);
        v.mExperienceValue=q.value;
        v.mTrackedDamageDecayThreshold=int(q.decay);
        v.mExperienceDistanceThreshold=q.radius;
        for (U i=0;i<count;++i) {
            auto& a=sources[i];
            const auto& p=q.source[i];
            blueprints[i]=std::make_unique<RUnitBlueprint>(names[i],&rules);
            auto& g=blueprints[i]->mGeneral;
            g.mEarnXPFromCombat=p.enabled;
            if (p.table) g.mExperienceTable="table";
            a.mConstant.mBlueprint=blueprints[i].get();
            a.mArmy=&army;
            a.mSim=&sim;
            a.GetAttributes().mValues[26]=p.factor;
            a.mUnitVariable.mFlags68[6]=p.blocked;
            a.mUnitVariable.mUnknown18=p.initial;
            a.mVariable.mTransform28.position={p.x,p.y,p.z};
            lua_getglobal(L,names[i]);Check(a.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
    }
    void Dead(U id,bool value) { sources[id].mVariable.mUnknown115=value; }
    void Invalidate(U id) { WEAK_InvalidateAll(sources[id].IUnit::mWeakHead); }
    void Hit(U tick,U id,float amount) {
        sim.mTick=int(tick);
        victim.RecordDamage(id<count?sources+id:nullptr,amount);
    }
    void Award(U tick,U id) {
        sim.mTick=int(tick);
        victim.DistributeExperience(id<count?sources+id:id==count?&other:nullptr);
        for (auto& u:sources) Show(u.mUnitVariable.mUnknown18);
    }
    void Trace() {
        Show(victim.mTrackedDamage.size());
        for (auto& r:victim.mTrackedDamage) {
            auto* p=r->mSource.Get();
            Show(p?U(p-sources):count);Show(Bits(r->mAmount));Show(r->mTick);
        }
        for (auto& u:sources) Show(u.IUnit::mWeakHead!=nullptr);
    }
    void Result() {
        auto* stat=army.data.Find("Experience_Earned");
        Show(stat?U(stat->mValue.load()):0);
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace experience
int main(int argc,char** argv) { return experience::Cases<experience::Native>(argc,argv); }
