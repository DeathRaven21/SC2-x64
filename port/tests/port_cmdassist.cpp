#include "cmdassist_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandAssistMove.h"
#include "../src/moho/CommandUnloadUnits.h"
#include "../src/moho/BuildOccupancy.h"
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

namespace cmdassist {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    RUnitBlueprint* first=nullptr;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { return category; }
    RBlueprint* AtOrdinal(int i) const override { Check(!i);return first; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Nav : IAiNavigator {
    gpg::Vector3 goal{};
    void SetSpeedThroughGoal(bool) override {}
    EAiNavigatorStatus GetStatus() const override { return AINAVSTATUS_Idle; }
    bool GetSpeedThroughGoal() const override { return false; }
    void AbortMove(bool) override { std::abort(); }
    gpg::Vector3 CurrentGoal() const override { return goal; }
};
struct Transport : IAiTransport {
    UnitSet cargo;
    Unit* blocked=nullptr;
    RUnitBlueprint* denied=nullptr;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool all) override { Show(0x50+all);return cargo; }
    bool CanLoad(const RUnitBlueprint* b) const override { return b!=denied; }
    bool CanLoadUnit(Unit* u) override { return u!=blocked; }
    void ResetPickup() override { Show(0x53); }
    void ClearWaiting() override { Show(0x54); }
    void PruneReservations() override { Show(0x55); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::AssistMove; };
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
    Unit v{&sim};
    std::unique_ptr<Unit> units[count];
    CUnitCommand commands[2];
    CUnitCommandQueue queue{&v},other,common;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&v,&sim,nullptr};
    Transport tr;
    CUnitAssistMoveTask* task=nullptr;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@assist"));
        lua_getglobal(L,"carrier");Check(v.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mRules=&rules;sim.mEntities=&db;sim.mMap=&map;sim.mLua=L;sim.mOccupancy=&space;
        bp.mFootprint={2,3,1,0,0,-50,50};
        v.mConstant.mBlueprint=&bp;v.mConstant.mEntity.value=1;v.mArmy=&army;
        v.mCommandQueue=&queue;
        queue.mCommands.emplace_back(&commands[0]);common.mCommands.emplace_back(&commands[0]);
        other.mCommands.emplace_back(&commands[1]);
        for (auto& b:cargo) b=std::make_unique<RUnitBlueprint>("cargo",&rules);
        rules.category.mHelper.mRules=&rules;rules.category.mSet.Add(0);
        rules.first=cargo[0].get();rules.first->mBlueprintOrdinal=0;
        army.mUnitSets.resize(1);
        CUnitAssistMoveTask blank;
        Check(!blank.mParent && !blank.mPathPending && !blank.mGoal.area.x0 && !blank.mCenter.x);
    }
    ~Native() { queue.mCommands.clear();common.mCommands.clear();other.mCommands.clear(); }
    static void Speed(RUnitBlueprint& b,bool fly,float speed,float radius) {
        b.mAir.mCanFly=fly;b.mAir.mMaxAirspeed=fly?speed:3;
        b.mPhysics.mMaxSpeed=fly?4:speed;b.mAI.mGuardScanRadius=radius;
    }
    void Start(const Trial& t) {
        v.mUnitVariable.mUnknown20=0x20;
        v.mTransport=t.transport?&tr:nullptr;
        v.mVariable.mLayer=ELayer(t.layer);
        Speed(bp,t.flight,t.speed,t.radius);
        v.mVariable.mTransform28.position={t.x,2,t.z};
        commands[0].mTarget=SCommandTarget(gpg::Vector3{t.targetX,1,t.targetZ});
        tr.denied=nullptr;tr.blocked=nullptr;
        for (U j=0;j<t.n;++j) {
            auto& a=t.passengers[j];
            auto& b=*cargo[j];
            b.mFootprint={std::uint8_t(a.sx),std::uint8_t(a.sz),1,0,0,-50,50};
            Speed(b,a.flight,a.speed,a.radius);
            units[j]=std::make_unique<Unit>(&sim);
            auto& u=*units[j];
            u.mConstant.mBlueprint=&b;u.mConstant.mEntity.value=10+j;
            u.mVariable.mTransform28.position={a.x,a.y,a.z};
            u.mUnitVariable.mPathMove=PMT_Invalid;
            u.mVariable.mUnknown115=a.skip==1;u.mUnknown1A1=a.skip==2;
            u.mVariable.mUnknown114=a.skip==3;
            if (a.skip==5) u.mUnit77C.Set(&v);
            if (a.skip==6) u.mUnit784.Set(&v);
            if (a.skip==7) tr.blocked=&u;
            if (a.skip==8) tr.denied=&b;
            u.mUnitVariable.mUnknown20=a.states;
            u.mCommandQueue=a.skip==4?&other:&common;
            nav[j].goal={a.tx,0,a.tz};
            u.mNavigator=a.skip==12?nullptr:&nav[j];
            army.mUnitSets[0].Insert(&u);
            if (j<t.loaded) tr.cargo.Insert(&u);
        }
        NavigationGoal goal{{int(t.gx),int(t.gz),int(t.gx+t.w),int(t.gz+t.h)},{2,3,4,5}};
        goal.layer=ELayer(t.layer);
        task=static_cast<CUnitAssistMoveTask*>(Factory{}.AssistMove(parent,goal));
        Check(task && thread.mTaskTop==task && task->mParent==&parent);
    }
    void Members(const UnitSet& set) {
        Show(set.mMembers.size());
        for (auto* e:set.mMembers) Show(e->mConstant.mEntity.value);
    }
    void Snapshot() {
        Show(task->mUnknown24);Show(task->mPathPending);Show(U(v.mUnitVariable.mUnknown20));
        Show(task->mGoal.area.x1);Show(task->mGoal.excluded.y1);Show(task->mGoal.layer);
        Show(Bits(task->mCenter.x));Show(Bits(task->mCenter.y));Show(Bits(task->mCenter.z));
    }
    void Select(const Trial& t) {
        for (U j=0;j<t.n;++j) if (units[j]->mNavigator) Show(task->ShouldTransport(*units[j]));
        Members(task->SelectPassengers());
        Show(task->mPathPending);
    }
    int Execute(U step) { task->mUnknown24=step;return task->Execute(); }
    void Child(U step) {
        auto* child=static_cast<CCommandTask*>(thread.mTaskTop);
        Show(child!=task);
        if (child==task) return;
        Check(child->mResultOut==&parent.mResult);
        if (step==1) {
            auto* p=dynamic_cast<CUnitLoadUnits*>(child);Check(p);
            Members(p->mRemaining);Show(p->mInitialCargo);
        } else if (step==2) {
            auto* p=dynamic_cast<CUnitUnloadUnits*>(child);Check(p);
            Show(p->mGoal.area.x0);Show(p->mGoal.area.y0);
            Members(p->mRequested);Show(p->mCommand.Get()!=nullptr);
        } else {
            auto* p=dynamic_cast<CUnitMoveTask*>(child);Check(p);
            Check(p->mParent==&parent);Show(Bits(p->mGoal.x));Show(Bits(p->mGoal.y));
            Show(p->mFixed);Show(p->mCommand.Get()!=nullptr);
        }
        delete child;Check(thread.mTaskTop==task);
    }
    void Drop() {
        CUnitCommandQueue queues[count];
        U n=0;
        for (auto* e:tr.cargo.mMembers) {
            auto& q=queues[n++];
            q.mUnit=e->AsUnit();q.mUnit->mCommandQueue=&q;
            q.mType=UNITCOMMAND_Move;q.ResetDirty();
        }
        v.mTransport=&tr;
        delete task;Check(thread.mTaskTop==&parent);
        for (U i=0;i<n;++i) { Show(queues[i].mType);Show(queues[i].Dirty()); }
        tr.cargo.mMembers.ResetStorage();
        Show(parent.mResult);Show(U(v.mUnitVariable.mUnknown20));
        v.mTransport=nullptr;army.mUnitSets[0].mMembers.ResetStorage();
        for (auto& u:units) if (u) { u->mNavigator=nullptr;u.reset(); }
        Check(db.mEntitySets.Empty());
    }
};
} // namespace cmdassist
int main(int argc,char** argv) { return cmdassist::Run<cmdassist::Native>(argc,argv); }
