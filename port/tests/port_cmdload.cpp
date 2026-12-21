#include "cmdload_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandLoadUnits.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace cmdload {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct Army : SimArmy {
    CAiBrain brain;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Nav : IAiNavigator {
    U id=0;
    void SetSpeedThroughGoal(bool) override {}
    EAiNavigatorStatus GetStatus() const override { return AINAVSTATUS_Idle; }
    bool GetSpeedThroughGoal() const override { return false; }
    void AbortMove(bool hard) override { Check(hard);Show(0x200+id); }
    void NotifyReset() override { Show(0x300+id); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::LoadUnits; };
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Army army;
    Sim sim;
    EntityDB db;
    STIMap map{side,side};
    gpg::BitArray2D bits{side,side},reserved{side,side};
    BuildOccupancy space{map,bits,bits,nullptr,&reserved};
    RUnitBlueprint bp{"carrier",&rules};
    std::unique_ptr<RUnitBlueprint> cargo[count];
    Nav nav[count];
    Unit v{&sim},beacon{&sim};
    std::unique_ptr<Unit> units[count];
    CUnitCommand commands[2];
    CUnitCommandQueue queue{&v},other,common;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&v,&sim,nullptr};
    std::unique_ptr<CAiTransportImpl> p;
    CUnitLoadUnits* task=nullptr;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@load"));
        lua_getglobal(L,"carrier");Check(v.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        lua_getglobal(L,"brain");Check(army.brain.Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mRules=&rules;sim.mEntities=&db;sim.mMap=&map;sim.mLua=L;sim.mOccupancy=&space;
        bp.mAir.mCanFly=true;bp.mFootprint={2,3,1,0,0,-50,50};
        v.mConstant.mBlueprint=&bp;v.mConstant.mEntity.value=1;v.mArmy=&army;
        v.mActor=std::make_unique<CAniActor>();v.mCommandQueue=&queue;
        v.mVariable.mTransform28.position={15,2,15};
        beacon.mVariable.mTransform28.position={13,0,12};
        v.mVariable.mLayer=LAYER_Land;
        queue.mCommands.emplace_back(&commands[0]);common.mCommands.emplace_back(&commands[0]);
        other.mCommands.emplace_back(&commands[1]);
        for (U j=0;j<count;++j) {
            nav[j].id=j;
            cargo[j]=std::make_unique<RUnitBlueprint>("cargo",&rules);
        }
        CUnitLoadUnits blank;
        Check(blank.mSelected.empty() && blank.mRemaining.mMembers.empty() &&
              !blank.mLoading && !blank.mInitialCargo && !blank.mTicks && !blank.mTeleporter && !blank.mComplete);
    }
    ~Native() { queue.mCommands.clear();common.mCommands.clear();other.mCommands.clear(); }
    void Start(const Trial& t) {
        v.mUnitVariable.mUnknown20=t.State();
        bp.mTransport.mStorageSlots=t.capacity;
        p=std::make_unique<CAiTransportImpl>(v);v.mTransport=p.get();
        p->mTeleporter=t.Teleport();
        if (t.mode==4 || t.mode==5) p->SetLinkedUnit(&beacon);
        UnitSet set;
        for (U j=0;j<t.n;++j) {
            auto& a=t.passengers[j];
            auto& b=*cargo[j];
            b.mSizeX=a.size[0];b.mSizeY=a.size[1];b.mSizeZ=a.size[2];b.mAverageDensity=a.size[3];
            b.mTransport.mStorageSize=a.slots;b.mTransport.mTeleportTime=j%2?1:-1;
            units[j]=std::make_unique<Unit>(&sim);
            auto& u=*units[j];
            u.mConstant.mBlueprint=&b;u.mConstant.mEntity.value=10+j;
            u.mVariable.mTransform28.position={a.x,a.y,a.z};
            u.mUnitVariable.mPathMove=a.skip==1?PMT_Invalid:PMT_Air;
            u.mVariable.mUnknown115=a.skip==2;u.mUnknown1A1=a.skip==3;
            if (a.skip==4) u.mUnit784.Set(&beacon);
            u.mUnitVariable.mUnknown20=(a.skip==5?1u<<7:a.skip==6?1u<<14:0) |
                                    (a.wait==1?1u<<22:a.wait==2?1u<<8:0);
            u.mCommandQueue=j%3?&common:&other;u.mNavigator=&nav[j];
            set.Insert(&u);
        }
        if (t.Waiting()) {
            p->SetWaiting(set);
            p->mWaitingFormation=std::make_unique<IFormationInstance>();
        }
        task=static_cast<CUnitLoadUnits*>(Factory{}.LoadUnits(parent,set));
        Check(task && thread.mTaskTop==task);
    }
    void Sync(U n) { for (U j=0;j<n;++j) units[j]->mCommandQueue=&common; }
    void Members(const UnitSet& set) {
        Show(set.mMembers.size());
        for (auto* e:set.mMembers) Show(e->mConstant.mEntity.value);
    }
    void Snapshot() {
        Show(task->mUnknown24);Show(task->mSelected.size());
        for (auto& c:task->mSelected) { Show(c.unit.Get()->GetId().value);Show(Bits(c.distanceSquared)); }
        Members(task->mRemaining);
        Show(Bits(task->mCenter.x));Show(Bits(task->mCenter.y));Show(Bits(task->mCenter.z));
        Show(task->mLoading);Show(task->mInitialCargo);Show(task->mTicks);Show(task->mTeleporter);Show(task->mComplete);
        State();
    }
    void State() {
        Show(U(v.mUnitVariable.mUnknown20));Show(U(v.mUnitVariable.mUnknown20>>32));
        auto r=v.mReservedArea;
        Show(r.x0);Show(r.y0);Show(r.x1);Show(r.y1);
        Show(p->mReserved);Show(p->mPickupDelay);Show(p->mPendingActive);Show(p->WaitingFormation()!=nullptr);
        Members(p->mPickup);Members(p->mPending);Members(p->Waiting());Members(p->Pending());
    }
    int Execute() { return task->Execute(); }
    void Finish(U end) {
        if (end==2 || end==3) task->mTicks=end==2?299:300;
        if (end>=4) {
            p->mPending.mMembers.ResetStorage();
            if (end==5) p->ClearWaiting();
        }
    }
    void Drop(const Trial& t) {
        delete task;Check(thread.mTaskTop==&parent);
        Show(parent.mResult);State();
        for (U j=0;j<t.n;++j) {
            Show(units[j]->mUnit784.Get()==&v);
            units[j]->mNavigator=nullptr;
        }
        p->SetLinkedUnit(nullptr);
        v.mTransport=nullptr;p.reset();
        for (U j=0;j<t.n;++j) units[j].reset();
        Check(db.mEntitySets.Empty());
        lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));lua_settop(L,0);
        Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace cmdload
int main(int argc,char** argv) { return cmdload::Run<cmdload::Native>(argc,argv); }
