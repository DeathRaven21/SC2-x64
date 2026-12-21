#include "platoon_order_host.h"
#include "engreclaim_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/PlatoonEngineerReclaim.h"
#include "../src/moho/Prop.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace ore {
using namespace aibrain64;
static gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }
struct Navigator : IAiNavigator {
    void SetSpeedThroughGoal(bool) override {}
    EAiNavigatorStatus GetStatus() const override { return EAiNavigatorStatus(0); }
    void AbortMove(bool flag) override { Check(!flag);Value(0xab); }
    bool GetSpeedThroughGoal() const override { return false; }
    gpg::Vector3 CurrentGoal() const override { Value(0xcd);return {12,13,14}; }
};

struct Native : porder::Native {
    Scenario q;
    struct Database : porder::Rules {
        EntityCategory resources;
        const EntityCategory& LookupCategory(const char* key) const override {
            return !std::strcmp(key,"RECLAIMABLE")?resources:Rules::LookupCategory(key);
        }
    } data;
    STIMap field{256,256};
    SpatialDB spatial{256,256};
    gpg::BitArray2D mask{256,256};
    BuildOccupancy space{field,mask,mask,&spatial};
    AiMarkerUtility markers{&sim};
    PathGrids grids;
    std::uint8_t cells[16*16]{};
    PathGrid layer{16,16,{},cells};
    RAiSkirmishArchetypeBlueprint plan{"plan",&catalog};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishBase base;
    AiSkirmishItem item;
    CPlatoon pool;
    Prop props[K];
    Entity ordinary;
    Entity* objects[K]{};
    std::unique_ptr<SpatialEntry> entries[K];
    Navigator nav;
    PlatoonTask* task=nullptr;
    PlatoonEngineerPatrolTask* patrol=nullptr;
    PlatoonEngineerReclaimTask* reclaim=nullptr;
    explicit Native(Scenario s) : porder::Native(Trial{s.Empty()?13:11}),q(s) {
        sim.mOccupancy=&space;
        sim.mMap=&field;
        sim.mRules=&data;
        if (s.Kind()!=22) data.resources.mSet.Add(32);
        sim.mGraphs=&markers;
        sim.mPathGrids=&grids;
        grids.regions={&layer,&layer};grids.costs={&layer,&layer};
        if (s.Rally()) markers.Add(MARKERTYPE_RallyPoint,Vec(s.Marker()),"rally");
        base.mPosition=Vec(s.Base());
        auto& state=*base.mState;
        state.mActive=true;
        state.mBrain=&game.self;
        state.mRadius=40.f;
        game.self.mCommandSpending=&strategy;
        strategy.mBases["INITIAL"]=&base;
        pool.mArmy=&game.army;pool.mSim=&sim;pool.mUniqueName="ArmyPool";
        game.army.mPlatoons={&platoon,&pool};
        for (int j=0;j<K;++j) {
            auto* p=objects[j]=j==1?&ordinary:props+j;
            p->mConstant.mEntity.value=100+j;
            p->mConstant.mBlueprint=types[0].get();
            p->mSim=&sim;
            p->mVariable.mTransform28.position=Vec(s.Spot(j));
            Check(entities.Index(*p));
            props[j].mReclaimMass=s.Mass(j);
            entries[j]=std::make_unique<SpatialEntry>(spatial,s.Mask(j),p);
            auto box=s.Bounds(j);
            entries[j]->Update({Vec(box.low),Vec(box.high)});
        }
        item.mCount=8;
        for (int j=0;j<2;++j) {
            auto& u=units[j];
            u.mVariable.mTransform28.position=Vec(s.Origin());
            u.mUnitVariable.mPathMove=s.Air()?PMT_Air:PMT_Land_Medium;
            u.mUnknown9AF=s.Connected();
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(s.Capable()?-1:0);
            u.mNavigator=&nav;
            if (s.Owner()) {
                base.UnitCompleted(u);
                u.mSkirmishItem=&item;
            }
            u.mVariable.mUnknown115=s.Dead(j);
            if (j && s.Extra()) platoon.Assign(u,SQUADCLASS_Attack);
        }
    }
    ~Native() {
        game.self.mCommandSpending=nullptr;
        game.army.mPlatoons.clear();
        for (auto& unit:units) unit.mNavigator=nullptr;
        for (auto* p:objects) entities.Unindex(*p);
    }
    void Sort() {
        Entity* a[K]{};
        U n=q.SortCount();
        for (U j=0;j<n;++j) a[j]=objects[j];
        auto origin=Vec(q.Origin());
        Value(ReclaimDistance{origin}(a[0],a[n-1]));
        detail::GameSorter<Entity**,ReclaimDistance> sorter{{origin}};
        Entity* heap[K]{};
        std::copy_n(a,n,heap);
        for (int j=int(n)/2;j-->0;) sorter.Sift(heap,j,int(n),heap[j]);
        for (U j=0;j<n;++j) Value(heap[j]->mConstant.mEntity.value);
        auto pop=[&](int size) {
            auto* tail=heap[size-1];
            heap[size-1]=heap[0];
            sorter.Sift(heap,0,size-1,tail);
        };
        pop(int(n));
        for (U j=0;j<n;++j) Value(heap[j]->mConstant.mEntity.value);
        for (int remain=int(n)-1;remain>1;--remain) pop(remain);
        for (U j=0;j<n;++j) Value(heap[j]->mConstant.mEntity.value);
        SortReclaimTargets(a,a+n,int(q.Budget()),origin);
        for (U j=0;j<n;++j) Value(a[j]->mConstant.mEntity.value);
    }
    void Begin() {
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
        auto& root=*platoon.mController;
        if (q.Patrol()) {
            PlatoonEngineerPatrolTask temp(root);
            Value(temp.mBuilder.Get()!=nullptr);
        }
        root.mType=q.Patrol()?ESKIRMISHPLATOONTASK_EngineerPatrol:ESKIRMISHPLATOONTASK_EngineerReclaim;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonTask*>(root.mThread->mTaskTop);
        patrol=dynamic_cast<PlatoonEngineerPatrolTask*>(task);
        reclaim=dynamic_cast<PlatoonEngineerReclaimTask*>(task);
        Check(q.Patrol()?patrol!=nullptr:reclaim!=nullptr);
    }
    int Phase() const { return task->mPhase; }
    int Step(int step) {
        auto* u=patrol?patrol->mBuilder.Get():reclaim->mBuilder.Get();
        if (u) {
            if (q.Moves(step)) u->mVariable.mTransform28.position.x+=.25f;
            if (q.State(step)) u->mUnitVariable.mUnknown20|=1u<<29;
            if (q.Killed(step)) u->mVariable.mUnknown115=true;
        }
        auto result=task->Execute();
        Value(result);Value(Phase());Value(u?u->GetId().value:0);
        Value(item.mCount);
        Value(patrol?U(patrol->mStationary):reclaim->mTarget.Get()?reclaim->mTarget.Get()->mConstant.mEntity.value:0);
        if (Phase()==1) {
            auto p=patrol?patrol->mPosition:reclaim->mPosition;
            Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
        }
        return result;
    }
    void LoseTarget() {
        auto* p=reclaim->mTarget.Get();
        Check(p!=nullptr);
        if (q.Expire()) WEAK_InvalidateAll(p->mWeakHead);
        else p->mUnknown1A1=true;
    }
    void Close() {
        platoon.mController.reset();
        for (auto& u:units) {
            Value(u.mSkirmishBase==&base);Value(u.mSkirmishItem!=nullptr);
            Value(platoon.Contains(u));Value(pool.Contains(u));
            Check(!u.IUnit::mWeakHead);
        }
    }
};
} // namespace ore

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return ore::Cases<ore::Native>(argc,argv);
}
