#include "pod_fixture.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandPod.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandRepair.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace pod {
using namespace Moho;
static gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }

struct Rules final : RRuleGameRules {
    EntityCategory values[8];
    const Data* t=nullptr;
    Rules() {
        for (U i=0;i<8;++i)
            for (U j=0;j<3;++j) if (i&(1u<<j)) values[i].mSet.Add(j);
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override { return values[t->Mask(name)]; }
};
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Transport final : IAiTransport {
    const Data& d;
    Unit& pod;
    Transport(const Data& d,Unit& u):d(d),pod(u) {}
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    void PlanLoading(const UnitSet& pods,SCoordsVec2 p) override {
        Check(pods.mMembers.size()==1 && pods.mMembers[0]==&pod);
        Show(0xa1);Show(Bits(p.x));Show(Bits(p.z));
    }
    void RemovePending(Unit* u,bool force) override { Check(u==&pod && force);Show(0xa2); }
    void Detach(Unit* u) override { Check(u==&pod);Show(0xa3); }
    bool Reserve(Unit& u,int index) override { Check(&u==&pod && index==-1);Show(0xa4);return d.Reserve(); }
    bool Attach(Unit& u) override { Check(&u==&pod);Show(0xa5);return d.n&32; }
    gpg::Vector3 BoardingPoint(Unit* u) const override { Check(u==&pod);Show(0xa6);return Vec(d.Goal()); }
    gpg::Vector3 BoardingDirection(Unit* u) const override { Check(u==&pod);Show(0xa7);return Vec(d.Direction()); }
};
struct Native final : CommandTaskFactory,CommandTaskActions {
    const Data& d;
    Sim sim;
    Rules rules;
    Army army;
    STIMap map{32,32};
    SpatialDB grid{32,32};
    gpg::BitArray2D ground{32,32},water{32,32};
    BuildOccupancy world{map,ground,water,&grid};
    RUnitBlueprint podBp{"pod",&rules},stationBp{"station",&rules};
    Unit pod{&sim},platform{&sim},items[3];
    Entity prop{&sim};
    CUnitMotion motion{pod};
    pod::Transport transport;
    CUnitCommand first,second;
    CUnitCommandQueue queue{&pod};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&pod,&sim,nullptr};
    CCommandTask* task=nullptr;
    static void Init() {}
    static void Finish() { Check(!CommandTaskInstanceCount() && !TaskInstanceCount()); }
    U Id(const Entity* e) const {
        if (!e) return 0;
        for (U i=0;i<3;++i) if (e==items+i) return 1+i;
        std::abort();
    }
    CCommandTask* Reclaim(CCommandTask& p,const SCommandTarget& t) override {
        Check(&p==&parent);
        Show(0xb1);Show(Id(t.mEntity.Get()));return nullptr;
    }
    void Kill(Unit& u,Entity* source,const char* kind,float amount) override {
        Check(&u==&pod && !source && !*kind && !amount);
        Show(0xb2);
    }
    void Add(Unit& u) {
        auto p=u.GetPosition();
        u.mSpatial=std::make_unique<EntitySpatialState>();
        u.mSpatial->entry=std::make_unique<SpatialEntry>(grid,0x100,&u);
        u.mSpatial->bounds={{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}};
        u.mSpatial->entry->Update(u.mSpatial->bounds);
    }
    explicit Native(const Data& d):d(d),transport(d,pod) {
        rules.t=&d;
        sim.mRules=&rules;sim.mMap=&map;sim.mOccupancy=&world;
        sim.mCommandActions=this;sim.mCommandTasks=this;
        Check(map.SetPlayableArea({0,0,32,32}));
        podBp.mBlueprintOrdinal=0;stationBp.mBlueprintOrdinal=1;
        podBp.mAI.mGuardScanRadius=12;
        pod.mConstant.mBlueprint=&podBp;platform.mConstant.mBlueprint=&stationBp;
        pod.mArmy=platform.mArmy=&army;
        pod.mCommandQueue=&queue;
        queue.mCommands.emplace_back(&first);
        if (d.Next()) queue.mCommands.emplace_back(&second);
        if (!d.Fixed()) pod.mUnitMotion=&motion;
        if (!d.NoTransport()) platform.mTransport=&transport;
        if (!d.Missing()) pod.mRelatedUnit.Set(&platform);
        if (d.Attached()) pod.mUnit77C.Set(&platform);
        if (d.Focus()) platform.mBuildTarget.Set(d.NonUnit()?&prop:static_cast<Entity*>(items));
        pod.mVariable.mUnknown115=d.Dead();
        pod.mUnknown1A1=d.Destroyed();
        platform.mVariable.mUnknown115=d.PlatformDead();
        pod.mVariable.mLayer=d.Land()?LAYER_Land:LAYER_Air;
        pod.mUnitVariable.mUnknown20=d.Flags();
        pod.mUnitVariable.mUnknown1C=d.Disabled()?16:0;
        pod.mUnitVariable.mFlags68[0]=d.Automatic();
        platform.mUnitVariable.mUnknown20=d.Action();
        pod.mVariable.mTransform28.position={8,2,10};
        platform.mVariable.mTransform28.position={9,1,12};
        platform.mVariable.mTransform44.position=platform.GetPosition()-Vec(d.Velocity());
        platform.mVariable.mUnknown60=1;
        motion.mUnknown5C=-2;
        if (d.Station()) Add(pod);
        for (U i=0;i<3;++i) {
            auto& u=items[i];
            u.mSim=&sim;u.mArmy=&army;u.mConstant.mBlueprint=&podBp;
            u.mVariable.mTransform28.position=u.mVariable.mTransform44.position=Vec(d.Candidate(i));
            u.mVariable.mUnknown1C[0]=d.Damage(i)?5:10;u.mVariable.mUnknown1C[1]=10;
            u.mUnitVariable.mUnknown20=d.Low(i);
            if (!i) {
                if (d.Near()==2) u.mVariable.mUnknown114=true;
                if (d.Near()==3) u.mVariable.mUnknown115=true;
                if (d.Near()==6) u.mVariable.mTransform44.position.x+=.125f;
                if (d.Near()==8) u.mUnitVariable.mUnknown20|=1ll<<44;
                if (d.FocusChild()) u.mBuildTarget.Set(&items[2]);
            }
            if (d.Station() && i<2) Add(u);
        }
        task=d.Dock()?PodDock(parent):PodAssist(parent);
        Check(task && thread.mTaskTop==task && task->mResultOut==&parent.mResult);
    }
    void State() {
        if (task) {
            U bound;
            if (d.Dock()) {
                auto& t=*static_cast<CUnitPodDock*>(task);
                Check(t.mParent==&parent);bound=t.mPlatform.Get()==&platform;
            } else {
                auto& t=*static_cast<CUnitPodAssist*>(task);
                Check(t.mParent==&parent);bound=t.mPlatform.Get()==&platform;
                Show(t.HasNextOrder());
            }
            Show(task->mUnknown24);Show(bound);
        }
        Show(parent.mResult);Show(pod.mUnitVariable.mUnknown20);
        Show(motion.mCarrierApproach);Show(Bits(motion.mUnknown5C));Show(motion.mUnknown8C);
        for (auto p:{motion.mDestination,motion.mDirection}) {
            Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        }
    }
    bool Step() {
        int delay=task->Execute();
        Show(delay);
        auto* child=thread.mTaskTop;
        if (child!=task) {
            if (auto* move=dynamic_cast<CUnitMoveTask*>(child)) {
                Check(move->mParent==task);
                Show(0xb3);Show(Bits(move->mGoal.x));Show(Bits(move->mGoal.y));Show(Bits(move->mRadiusSquared));
            } else {
                auto* repair=dynamic_cast<CUnitRepairTask*>(child);
                Check(repair && repair->mResultOut==&parent.mResult);
                Show(0xb4);Show(Id(repair->mTarget.Get()));Show(repair->mAssisting);
            }
            delete child;
            Check(thread.mTaskTop==task);
        }
        return delay!=kTaskDone;
    }
    void Close() {
        delete task;task=nullptr;
        Check(thread.mTaskTop==&parent);
        State();
        queue.mCommands.clear();
        pod.mRelatedUnit.Set(nullptr);pod.mUnit77C.Set(nullptr);
        Check(!platform.IUnit::mWeakHead);
    }
};
} // namespace pod
int main(int argc,char** argv) { return pod::Cases<pod::Native>(argc,argv); }
