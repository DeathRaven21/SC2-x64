#include "cmdr_native.h"
#include "structure_ability_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonStructure.h"

namespace structureAct {
using namespace aibrain64;
struct Driver : cmdr::Native,IAiCommandILDispatch {
    STIMap map{128,128};
    CInfluenceMap influence;
    AiSkirmishResourceManager local{sim};
    CUnitCommandIL urgent;
    std::unique_ptr<RAbilityBlueprint> abilities[2];
    PlatoonTask* task=nullptr;
    void Wake() override { ++wakes; }
    void DetachAll() override { std::abort(); }
    explicit Driver(Case s) : cmdr::Native(cmdr::Scenario{4}) {
        sim.mMap=&map;
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.enemy.mConstant.mIndex=1;
        game.army.mVariable.mSets[2].Add(1);
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        influence.mCells[0].mObserved[1].mValues[3]=s.Inner();
        influence.mCells[3].mObserved[1].mValues[3]=s.Outer();
        actor.mVariable.mTransform28.position={8,0,8};
        actor.mCommandIL=&urgent;urgent.mUnit=&actor;actor.mDispatchIL=this;
        actor.mUnitVariable.mAbilities.resize(2);
        for (int i=0;i<2;++i) {
            auto& info=actor.mUnitVariable.mAbilities[i];
            abilities[i]=std::make_unique<RAbilityBlueprint>(s.Ability(i),&catalog);
            auto& bp=*abilities[i];
            info.mBlueprint=&bp;
            info.mEnabled=s.Enabled(i);info.mActivated=s.Active(i);
            info.mCooldownTick=s.Cooldown(i);info.mState=EAbilityStateType(s.State(i));
            bp.mResourceId.mName=s.Ability(i);
            bp.mResource.mOnActivate.mSourceAmount=s.SourceCost();
            bp.mCooldown=.5f;bp.mDuration=s.Duration();
        }
        Run(game.vm,s.Script());
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        base.mResources=&local;
        for (auto r:{ECON_ENERGY,ECON_MASS}) local.Credit(s.Local(r),ESKIRMISHRES_Slush,r);
        if (s.HasBase()) platoon.mSkirmishBase=&base;
        platoon.mFlag12F=true;
        auto& root=*platoon.mController;
        root.mType=ESkirmishPlatoonTaskType(s.Id());
        Check(!root.Execute());
        task=dynamic_cast<PlatoonTask*>(root.mThread->mTaskTop);
        Check(task);
        switch (s.Kind()) {
        case 0: Check(dynamic_cast<PlatoonMagnetTask&>(*task).mUnit.Get()==&actor);break;
        case 1: Check(dynamic_cast<PlatoonAegisTask&>(*task).mUnit.Get()==&actor);break;
        case 2: Check(dynamic_cast<PlatoonMassFabTask&>(*task).mUnit.Get()==&actor);break;
        case 3: Check(dynamic_cast<PlatoonIlluminatorTask&>(*task).mUnit.Get()==&actor);break;
        }
        task->mPhase=s.Phase();
        actor.mVariable.mUnknown115=s.Dead();
    }
    void Tick() {
        Value(platoon.mFlag12F);
        Value(task->Execute());Value(task->mPhase);
        Value(wakes);Value(urgent.mCommands.size());
        for (auto& link:urgent.mCommands) {
            auto* c=link.Get();
            Check(c && c->mData.Push());
            lua_getfield(game.L,-1,"AbilityId");
            std::printf("%s ",lua_tostring(game.L,-1));
            lua_pop(game.L,2);
            Value(c->mVariable.mType);Value(c->mVariable.mTarget.mType);
            delete c;
            Check(!link.Get());
        }
        Run(game.vm,"result=tostring(actor.checks)");
        std::printf("checked=%s ",Result(game.vm).c_str());
        Check(!lua_gettop(game.L) && db.mCommands.empty());
    }
};

void LostMember() {
    // A magnet or converter can still have a base while its last member expires.
    for (unsigned n:{0u,2u}) {
        Driver d(Case{n});
        WEAK_InvalidateAll(d.actor.IUnit::mWeakHead);
        Check(d.task->Execute()==kTaskDone && d.urgent.mCommands.empty());
        d.Close();
    }
}
} // namespace structureAct

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    structureAct::LostMember();
    return structureAct::Cases<structureAct::Driver>(argc>1?std::atoi(argv[1]):1024);
}
