#include "recon_target_host.h"
#include "guard_base_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/PlatoonTransportTask.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonGuard.h"

namespace guardBase {
using namespace aibrain64;
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        Plan plan{};
        EntityCategory ParseCategory(const char* text) override {
            std::printf("(%s) ",text);
            EntityCategory out;
            for (int i=1;i<N;++i) if (plan.Hit(text,i)) out.mSet.Add(32+i);
            return out;
        }
    } rules;
    AiSkirmishBase initial;
    std::unique_ptr<CAiTransportImpl> transport;
    CPlatoon pool;
    std::uint8_t costs[128*128]{};
    PathGrid grid{128,128,{0,0},costs};
    PathGrids paths;
    PlatoonExpansionGuardTask* expansion=nullptr;
    void ConfigureExpansion(Plan t) {
        using cmdr::Vec;
        actor.mVariable.mTransform28.position=Vec(t.Start());
        types[0]->mAI.mGuardScanRadius=65.f;
        paths.regions.resize(8,&grid);paths.costs.resize(8,&grid);
        sim.mPathGrids=&paths;
        actor.mUnitVariable.mPathMove=EPathMoveType(0);
        auto& gun=*attacker.mWeapons.front();
        gun.mEnabled=true;
        gun.mAttributes.mMaxRadius=t.Gun();
        game.army.mVariable.mSets[1].Add(2);
        initial.mPosition=Vec(t.Home());
        initial.mState->mActive=true;
        if (t.Initial()) strategy.mBases["INITIAL"]=&initial;
        if (t.Site()) strategy.mBases["expansion"]=&base;
        if (t.Graph()) {
            auto& nodes=utility.mTrees["LandGraph"].mNodes;
            auto& a=nodes["A"];auto& b=nodes["B"];auto& c=nodes["C"];
            a.mName="A";b.mName="B";c.mName="C";
            a.mPosition=Vec(t.Start());b.mPosition=Vec(t.Bend());c.mPosition=Vec(t.Center());
            a.mAdjacent={"B"};b.mAdjacent={"C"};
        }
        types[0]->mTransport.mStorageSize=t.Airlift()?1:-1;
        if (t.Airlift()) {
            types[4]->mTransport.mStorageSlots=2;
            auto& ferry=units[4];
            ferry.mArmy=&game.army;
            ferry.mVariable.mUnknown115=false;
            transport=std::make_unique<CAiTransportImpl>(ferry);
            ferry.mTransport=transport.get();
            rules.carriers.mSet.Add(36);
            pool.Assign(ferry,SQUADCLASS_Unassigned);
        }
    }
    AiMarkerUtility utility{&sim};
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    CInfluenceMap influence;
    PlatoonBaseGuardTask* task=nullptr;
    explicit Driver(Plan t) : reconTarget::Native(t.Scene()) {
        rules.plan=t;
        for (int i=1;i<N;++i) rules.empty.mSet.Add(32+i);
        sim.mRules=&rules;sim.mMap=&ground;
        ground.SetWater(Trial{11}.Water(),Trial{11}.Height());
        sim.mArmies={&game.army,&game.enemy,&game.army};
        game.enemy.mConstant.mIndex=1;game.army.mVariable.mSets[2].Add(1);
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        influence.mCells[0].mObserved[1].mValues[6]=t.Threat();
        sim.mGraphs=&utility;
        if (t.Marker()) utility.Add("RallyPoint",cmdr::Vec(t.Rally()),"rally");
        base.mState->mActive=t.Active();base.mState->mRadius=t.Radius();
        base.mPosition=cmdr::Vec(t.Center());
        platoon.mSkirmishBase=t.Bound()?&base:nullptr;
        platoon.mFlag12F=true;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        pool.mArmy=&game.army;pool.mSim=&sim;pool.mUniqueName="ArmyPool";
        if (t.Pool()) pool.AddSquad(SQUADCLASS_Unassigned,"None");
        game.army.mPlatoons={&platoon,&pool};
        if (t.expansion) ConfigureExpansion(t);
        Run(game.vm,"actor={}");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        auto& root=*platoon.mController;
        root.mType=ESkirmishPlatoonTaskType(t.Type());
        Check(!root.Execute());
        if (t.expansion) {
            expansion=dynamic_cast<PlatoonExpansionGuardTask*>(root.mThread->mTaskTop);
            Check(expansion);
            Value(expansion->mExpansion==&base);Value(Bits(expansion->mRange));
            if (expansion->mExpansion && t.Phase()) expansion->mPhase=3;
        } else {
            task=dynamic_cast<PlatoonBaseGuardTask*>(root.mThread->mTaskTop);
            Check(task);
            task->mPhase=t.Phase();
        }
        Value(platoon.mFlag12F);
    }
    int Step(int j) {
        if (expansion) {
            if (j==rules.plan.Arrival()) actor.mVariable.mTransform28.position=cmdr::Vec(rules.plan.Center());
            if (j==5) {
                auto& scores=influence.mCells[influence.Index(base.mPosition)].mObserved[2].mValues;
                scores[7]=rules.plan.Air();scores[8]=rules.plan.Surface();
            }
        }
        auto& target=expansion?expansion->mTarget:task->mTarget;
        if (auto* u=target.Get();u && j==(expansion?4:2)) {
            if (rules.plan.Change()==1) u->mVariable.mUnknown115=true;
            if (rules.plan.Change()==2) u->mVariable.mTransform28.position.x+=150.f;
            if (rules.plan.Change()==3) u->mVariable.mTransform28.position.y+=150.f;
        }
        int result=expansion?expansion->Execute():task->Execute();
        Value(result);Value(expansion?expansion->mTicks:task->mTicks);
        Value(target.Get()?target.Get()->mConstant.mEntity.value:0);
        if (expansion) {
            Value(expansion->mPhase);Value(expansion->mBacking);
            auto* lift=dynamic_cast<PlatoonTransportTask*>(expansion->mThread->mTaskTop);
            Value(lift!=nullptr);
            if (lift) {
                for (auto p:{lift->mGoal,lift->mBase}) { Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z)); }
                result=kTaskDone;
            }
        }
        Value(actor.mPlatoon==&pool);
        Report();
        return result;
    }
    void Finish() {
        Close();game.army.mPlatoons.clear();strategy.mBases.clear();
        units[4].mTransport=nullptr;
    }
};
} // namespace guardBase

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return guardBase::Cases<guardBase::Driver>(argc>1?std::atoi(argv[1]):540);
}
