#include "cmdr_native.h"
#include "nuc_plan_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonNUC.h"
#include "../src/moho/WeaponBlueprint.h"

namespace nucPlan {
using namespace aibrain64;
struct Driver : cmdr::Native,AiSkirmishItemActions {
    Case test;
    struct Attack : CAiAttackerImpl {
        U clears=0;
        void SetDesiredTarget(const SCommandTarget& target) override {
            Check(target.mType==STITARGET_None);
            ++clears;
        }
    } attacker;
    RWeaponBlueprint bp{"cannon",&catalog};
    Unit cargo[21];
    AiMarkerUtility utility{&sim};
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    std::uint8_t region[128*128]{},cost[128*128]{};
    PathGrid r{128,128,{0,0},region},c{128,128,{0,0},cost};
    PathGrids paths;
    CInfluenceMap influence;
    PlatoonNUCTask* task=nullptr;
    bool CanApply(Unit& u) override {
        Check(&u==&actor);
        Value(100);
        return test.Eligible();
    }
    void Apply(Unit& u,CAiBrain& brain) override {
        Check(&u==&actor && &brain==&game.self && u.mSkirmishItem==&item);
        Value(200);
    }
    explicit Driver(Case t) : cmdr::Native({4}),test(t) {
        aibrain64::Run(game.vm,carrier::init);
        sim.mMap=&ground;sim.mPathGrids=&paths;sim.mGraphs=&utility;
        if (t.Marker()) utility.Add("RallyPoint",{5,5,6},"landing");
        paths.regions.resize(8,&r);paths.costs.resize(8,&c);
        std::memset(region,1,sizeof region);
        if (t.Blocked()) std::memset(cost,255,sizeof cost);
        for (int i=0;i<129*129;++i) elevation.Data()[i]=1+i%247;
        sim.mArmies={&game.army,&game.enemy};
        game.enemy.mConstant.mIndex=1;game.army.mVariable.mSets[2].Add(1);
        game.army.mConstant.mIndex=0;game.army.SetUnitCap(100);
        game.army.mVariable.mUnknown16C=t.Rush()?30:0;
        game.army.mVariable.mUnknown170=t.Radius();
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int i=0;i<16;++i) {
            auto& score=influence.mCells[i].mObserved[1].mValues;
            score[9]=t.Economy(i);score[6]=t.Defense(i);
        }
        for (int i=0;i<N;++i) types[i]->mGeneral.mCapCost=i?0:t.Cost();
        actor.mVariable.mTransform28.position={8,1,8};
        actor.mUnitVariable.mUnknown20=t.Building()?32:0;
        actor.mUnitVariable.mFlags68[3]=t.Disabled();
        actor.mSkirmishBase=t.Base()?&base:nullptr;
        actor.mSkirmishItem=t.Busy()?&item:nullptr;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed()?~0u:0);
        item.mActions=this;
        base.mState->mFactories->mBrain=&game.self;
        base.mState->mFactories->mItems.push_back(&item);
        bp.mTargetPathType=PMT_Land_Small_Water_Surface;
        bp.mHeadingArcRange=180;bp.mCannotAttackGround=t.NoGround();
        auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        gun->mUnit=&actor;gun->mSim=&sim;gun->mAttacker=&attacker;
        gun->mBlueprint=&bp;gun->mEnabled=true;gun->mFlags7C=t.AirOnly()?16:1;
        gun->mAttributes.SetMaxRadius(t.Range());
        gun->mAttributes.mMaxHeightDiff=16;
        Check(!actor.WeaponAt(0));
        actor.mAttacker=&attacker;attacker.mUnit=&actor;
        Check(actor.WeaponAt(0)==gun.get() && !actor.WeaponAt(1));
        for (int i=0;i<t.Count();++i) {
            auto& u=cargo[i];
            u.mConstant.mEntity.value=40+i;
            u.mConstant.mBlueprint=types[1].get();
            u.mArmy=&game.army;u.mSim=&sim;
            actor.mAttachedEntities.emplace_back(&u);
        }
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_NUCAttack;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonNUCTask*>(root.mThread->mTaskTop);
        Check(task && task->mCannon.Get()==&actor);
        Check(entities.mEntitySets.mPrev==&task->mCargo.Link());
        Value(Bits(task->mRange));
        task->mPhase=t.InitialPhase();
        actor.mVariable.mUnknown115=t.Dead();
    }
    int Step() {
        int result=task->Execute();
        Value(result);Value(task->mPhase);Value(task->mCargo.mMembers.size());Value(attacker.clears);
        Trace();Report();
        return result<0?-1:task->mPhase;
    }
    void Unload() {
        queues[0].Clear();
        actor.mAttachedEntities.clear();
        if (test.Capture()) actor.mVariable.mUnknown115=true;
    }
    void Finish() {
        auto& all=game.army.mPlatoons;
        Value(all.size());
        if (!all.empty()) {
            auto* group=all.front();
            auto* squad=group->GetSquad(SQUADCLASS_Attack);
            Check(squad && all.size()==1);
            Value(group->mController->mType);Value(squad->mMembers.size());
            for (auto& child:cargo) Value(child.mPlatoon==group);
            game.army.Disband(*group);
        }
        actor.mAttachedEntities.clear();actor.mAttacker=nullptr;
        auto* before=task->mCargo.Link().mPrev;
        Close();
        Check(entities.mEntitySets.mPrev==before);
    }
};
} // namespace nucPlan

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return nucPlan::Cases<nucPlan::Driver>(argc>1?std::atoi(argv[1]):768);
}
