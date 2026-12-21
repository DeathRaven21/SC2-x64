#include "cmdferry_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandFerry.h"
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

namespace cmdferry {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory land,air,beacon,factory,commander,yes,no;
    RUnitBlueprint* catalog[2]{};
    RUnitBlueprint* reply=nullptr;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RBlueprint* AtOrdinal(int i) const override { Check(i==0 || i==1);return catalog[i]; }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Check(id.mName=="target");Show(0xf0);return reply;
    }
    bool can=false;
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"LAND")) return land;
        if (!std::strcmp(key,"TRANSPORTATION")) return air;
        if (!std::strcmp(key,"FACTORY")) return factory;
        if (!std::strcmp(key,"FERRYBEACON")) return beacon;
        if (!std::strcmp(key,"COMMAND")) return commander;
        if (!std::strcmp(key,"CANTRANSPORTCOMMANDER")) return can?yes:no;
        return no;
    }
    Rules() {
        land.mHelper.mRules=air.mHelper.mRules=this;
        land.mSet.Add(0);air.mSet.Add(1);factory.mSet.Add(1);beacon.mSet.Add(2);
        yes.mSet.Add(0);
    }
};
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Capture : SimSpawnService {
    Unit* owner=nullptr;
    Unit* next=nullptr;
    bool created=false;
    VTransform pose{};
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mArmy==owner->mArmy && c.mBlueprint==next->GetUnitBlueprint() &&
              !c.mBuilder && !c.mMode && c.mFlag24 && !c.mFlag25 && c.mFlag30 && !created);
        created=true;pose=c.mPose;
        return next;
    }
};
struct Nav : IAiNavigator {
    gpg::Vector3 goal{};
    void SetSpeedThroughGoal(bool) override {}
    EAiNavigatorStatus GetStatus() const override { return AINAVSTATUS_Idle; }
    bool GetSpeedThroughGoal() const override { return false; }
    void AbortMove(bool stop) override { Show(0xb0+stop); }
    gpg::Vector3 CurrentGoal() const override { return goal; }
};
struct Transport : IAiTransport {
    UnitSet cargo;
    Unit* blocked=nullptr;
    RUnitBlueprint* denied=nullptr;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool all) override { Show(0x50+all);return cargo; }
    bool CanLoad(const RUnitBlueprint* b) const override { Show(b?0xc1:0xc0);return b && b!=denied; }
    bool CanStore(const RUnitBlueprint& b) const override { return &b!=denied; }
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
struct Factory : CommandTaskFactory { using CommandTaskFactory::Ferry;using CommandTaskFactory::GuardFerry; };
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
    Capture spawn;
    Transport tr,second;
    CAiBuilderImpl builder;
    std::unique_ptr<RUnitBlueprint> blueprints[8];
    Unit v{&sim},factory{&sim},beacon{&sim},leader{&sim};
    std::unique_ptr<Unit> passengers[count];
    CUnitCommand commands[9];
    CUnitCommandQueue queue{&v},orders{&leader},producing{&factory},pending;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&v,&sim,nullptr};
    CUnitFerryTask* task=nullptr;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@cmdferry"));
        lua_getglobal(L,"carrier");Check(v.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mRules=&rules;sim.mEntities=&db;sim.mMap=&map;sim.mLua=L;sim.mOccupancy=&space;
        sim.mSpawn=&spawn;spawn.owner=&v;spawn.next=&beacon;
        for (U j=0;j<8;++j) {
            auto& b=blueprints[j];
            b=std::make_unique<RUnitBlueprint>("unit",&rules);
            b->mFootprint={2,3,1,0,0,-50,50};b->mBlueprintOrdinal=j;
            if (j<2) rules.catalog[j]=b.get();
        }
        U k=0;
        for (auto* u:{&v,&factory,&beacon,&leader}) {
            u->mArmy=&army;u->mConstant.mEntity.value=k+1;
            u->mConstant.mBlueprint=blueprints[k++].get();
        }
        v.mCommandQueue=&queue;factory.mCommandQueue=&producing;leader.mCommandQueue=&orders;
        factory.mBuilder=&builder;leader.mTransport=&second;v.mTransport=&tr;
        army.sim=&sim;army.mLastUnitOrdinal=1;army.mUnitSets.resize(2);
        army.mUnitSets[1].Insert(&leader);
        pending.mCommands.emplace_back(&commands[0]);pending.mCommands.emplace_back(&commands[8]);
        commands[8].mVariable.mType=UNITCOMMAND_TransportLoadUnits;
        rules.commander.mSet.Add(6);
    }
    ~Native() {
        pending.mCommands.clear();v.mTransport=leader.mTransport=nullptr;
        factory.mBuilder=nullptr;army.mUnitSets[1].mMembers.ResetStorage();
    }
    void Start(const Trial& t) {
        rules.can=t.CarriesCommander();rules.reply=t.mode==Spawn?blueprints[2].get():nullptr;
        if (t.Commander(0)) rules.commander.mSet.Add(4);else rules.commander.mSet.Remove(4);
        blueprints[0]->mAI.mBeaconName=t.mode==Spawn || t.mode==Missing?"target":"";
        blueprints[0]->mAir.mStartTurnDistance=t.Radius();
        tr.blocked=nullptr;tr.denied=second.denied=nullptr;
        spawn.created=false;
        v.mUnitVariable.mUnknown20=0x20|(std::int64_t(t.Flags())<<32);
        v.mVariable.mTransform28.position={t.X(0)+(t.StartFar()?8.f:1.f),2,t.Z(0)};
        for (auto* u:{&beacon,&leader,&factory}) {
            u->mVariable.mTransform28.position={t.X(0),5,t.Z(0)};
            u->mVariable.mUnknown115=false;
        }
        leader.mGuardTarget.Set(t.Factory()?&factory:nullptr);
        leader.mUnitVariable.mUnknown20=(t.Following() || t.SignalOrder()?0x200000:0)|
                                      (t.LeaderMoving()?4:0);
        commands[0].mUnit.Set(t.mode==Direct?&beacon:nullptr);
        commands[4].mUnit.Set(t.Match()?&beacon:nullptr);
        for (U j=0;j<8;++j) {
            auto& c=commands[j];
            c.mTarget=SCommandTarget(gpg::Vector3{t.X(j),1,t.Z(j)});
            c.mVariable.mType=EUnitCommandType(t.OrderType(j%4));
        }
        for (U j=0;j<t.RouteSize();++j) {
            queue.mCommands.emplace_back(t.Null(j)?nullptr:&commands[j]);
            orders.mCommands.emplace_back(t.Null(j)?nullptr:&commands[j+4]);
            builder.Commands().emplace_back(t.Null(j)?nullptr:&commands[j+4]);
        }
        for (U j=0;j<count;++j) {
            auto skip=t.Filter(j);
            passengers[j]=std::make_unique<Unit>(&sim);
            auto& u=*passengers[j];
            auto* bp=blueprints[4+j].get();
            u.mConstant.mBlueprint=bp;u.mConstant.mEntity.value=10+j;
            u.mUnitVariable.mPathMove=PMT_Invalid;
            u.mVariable.mUnknown115=skip==1;u.mUnknown1A1=skip==2;u.mVariable.mUnknown114=skip==3;
            u.mUnitVariable.mUnknown20=t.State(j);
            if (skip==5) u.mUnit784.Set(&v);
            if (skip==8) tr.blocked=&u;
            if (skip==9) tr.denied=bp;
            if (skip==12) second.denied=bp;
            u.mCommandQueue=t.Pending(j)?&pending:&producing;
            if (t.Pending(j)) u.mRelatedUnit.Set(&factory);
            auto focus=t.Target(j);
            u.mBuildTarget.Set(focus==1?&factory:focus==2?&beacon:focus==3?&leader:nullptr);
            army.mUnitSets[0].Insert(&u);
            if (j==0 && t.Loaded()) tr.cargo.Insert(&u);
        }
        if (t.Factory() && t.seed%4!=1) {
            commands[7].mVariable.mType=t.seed%4==3?UNITCOMMAND_Move:UNITCOMMAND_BuildFactory;
            commands[7].mConstant.mBlueprint=t.seed%4==2?nullptr:blueprints[4].get();
            producing.mCommands.emplace_back(&commands[7]);
        }
        auto* guarded=t.Guard()==1?&factory:t.Guard()==2?&beacon:&leader;
        gpg::Vector3 start{t.X(0),5,t.Z(0)};
        task=static_cast<CUnitFerryTask*>(t.DirectOrder()?Factory{}.Ferry(parent,start):
                                               Factory{}.GuardFerry(parent,guarded));
        Check(task && thread.mTaskTop==task && task->mParent==&parent);
        if (t.mode==Expired) leader.mUnitVariable.mUnknown20=0;
        if (t.Lost()) guarded->mVariable.mUnknown115=true;
        Show(spawn.created);
        if (spawn.created) {
            auto& q=spawn.pose.rotation;
            auto& p=spawn.pose.position;
            for (float x:{q.w,q.x,q.y,q.z,p.x,p.y,p.z}) Show(Bits(x));
        }
        Show(commands[0].mUnit.Get()==&beacon);
    }
    void Members(const UnitSet& set) {
        Show(set.mMembers.size());
        for (auto* e:set.mMembers) Show(e->mConstant.mEntity.value);
    }
    void Snapshot() {
        Show(task->mUnknown24);Show(task->mIndex);Show(task->mFollowing);
        Show(U(v.mUnitVariable.mUnknown20));Show(U(v.mUnitVariable.mUnknown20>>32));
        for (auto x:{task->mStart.x,task->mStart.y,task->mStart.z}) Show(Bits(x));
        for (auto* u:{task->mGuarded.Get(),task->mFactory.Get(),task->mBeacon.Get()})
            Show(u?u->GetId().value:0);
    }
    void Select(const Trial&) {
        Members(task->SelectPassengers());
        if (task->mFactory.Get()) Show(task->FactoryPending());
    }
    int Execute(U step,U index) {
        task->mUnknown24=step;task->mIndex=int(index);
        return task->Execute();
    }
    void Child(U step) {
        auto* child=static_cast<CCommandTask*>(thread.mTaskTop);
        Show(child!=task);
        if (child==task) return;
        Check(child->mResultOut==&parent.mResult);
        if (step==0) {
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
    U Phase() const { return task->mUnknown24; }
    int Beat() { return task->Execute(); }
    void Drop(bool abort) {
        Nav nav;
        if (abort) v.mNavigator=&nav;
        delete task;v.mNavigator=nullptr;Check(thread.mTaskTop==&parent);
        Show(parent.mResult);Show(U(v.mUnitVariable.mUnknown20));Show(U(v.mUnitVariable.mUnknown20>>32));
        tr.cargo.mMembers.ResetStorage();army.mUnitSets[0].mMembers.ResetStorage();
        for (auto& p:passengers) p.reset();
        queue.mCommands.clear();orders.mCommands.clear();producing.mCommands.clear();builder.Commands().clear();
        commands[0].mUnit.Set(nullptr);commands[4].mUnit.Set(nullptr);
        Check(db.mEntitySets.Empty());
        lua_getglobal(L,"events");std::printf("%s",lua_tostring(L,-1));lua_settop(L,0);
        Check(!vm.Run("events=''","@cmdferry"));
    }
};
} // namespace cmdferry
int main(int argc,char** argv) { return cmdferry::Run<cmdferry::Native>(argc,argv); }
