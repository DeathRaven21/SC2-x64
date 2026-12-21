#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandCallTransport.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdpickup_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdpickup {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::CallTransport; };

struct World {
    Sim sim;
    EntityDB db;
    Unit u{&sim},v{&sim};
    CUnitMotion motion{u};
    CUnitCommand cmd[2];
    CUnitCommandQueue cargo{&u},carrier{&v};
    std::unique_ptr<CAiTransportImpl> p;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&u,&sim,nullptr};
    CUnitCallTransport* task=nullptr;
    ~World() {
        cargo.mCommands.clear();carrier.mCommands.clear();
        u.mVariable.mUnknown115=true;v.mTransport=nullptr;p.reset();
        Check(db.mEntitySets.Empty() && thread.mTaskTop==&parent);
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Army army;
    RUnitBlueprint bp{"transport",&rules};
    STIMap map{16,16};
    unsigned char regions[256]{};
    PathGrid region{16,16,{},regions};
    PathGrids grids;
    std::unique_ptr<World> w;
    unsigned entry=0;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@pickup"));
        CUnitCallTransport blank;
        Show(blank.mCarrier.Get()!=nullptr);Show(blank.mCarrier.mNext!=nullptr);
        Show(blank.mBoarded);Show(Bits(blank.mTime));
        for (auto* p:{&blank.mStart,&blank.mEnd}) {
            U words[7];std::memcpy(words,p,sizeof words);for (U x:words) Show(x);
        }
        Show(blank.mRetries);
        Check(map.SetPlayableArea({0,0,16,16}));
        grids.regions.resize(6,&region);
        bp.mTransport.mStorageSize=3;
    }
    void Begin(const Trial& t) {
        entry=t.id%3;w=std::make_unique<World>();
        auto& sim=w->sim;auto& u=w->u;auto& v=w->v;
        std::memset(regions,1,sizeof regions);if (t.unreachable) regions[2+3*16]=255;
        sim.mRules=&rules;sim.mEntities=&w->db;sim.mMap=&map;sim.mLua=L;sim.mPathGrids=&grids;
        for (Unit* a:{&u,&v}) {
            a->mConstant.mBlueprint=&bp;a->mArmy=&army;a->mConstant.mEntity.value=1+(a==&v);
            a->mVariable.mLayer=LAYER_Land;
            a->mVariable.mTransform28={{1,0,0,0},{a==&u?2.f:2.f+t.distance,a==&u?0.f:19.f,3}};
            lua_getglobal(L,a==&u?"cargo":"carrier");
            Check(a->CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        v.mVariable.mTransform28.rotation={.8f,0,.6f,0};
        u.mCommandQueue=&w->cargo;v.mCommandQueue=&w->carrier;
        w->cargo.mCommands.emplace_back(&w->cmd[0]);
        w->carrier.mCommands.emplace_back(&w->cmd[t.different]);
        u.mUnitVariable.mUnknown20=t.CargoState();
        v.mUnitVariable.mUnknown20=t.CarrierState()|(std::int64_t(t.holding)<<43);
        u.mUnitVariable.mPathMove=EPathMoveType(t.path);bp.mTransport.mStorageRange=t.range;
        w->motion.mVertical=VerticalMotion::Bottom;
        if (t.kind!=4) u.mUnitMotion=&w->motion;
        v.mVariable.mUnknown115=t.kind==1;u.mVariable.mUnknown115=t.kind==3;
        w->p=std::make_unique<CAiTransportImpl>(v);
        if (t.kind!=2) v.mTransport=w->p.get();
        if (t.pending) w->p->mPending.Insert(&u);
        w->p->mPickup.Insert(&u);w->p->mReserved=3;
        if (t.active) w->p->ActivatePending();
    }
    bool Create(U kind) {
        auto& task=w->task;
        if (entry==0 || !kind) task=CreateCallTransport(w->parent,kind?&w->v:nullptr);
        else if (entry==1) {
            Factory factory;task=dynamic_cast<CUnitCallTransport*>(factory.CallTransport(w->parent,w->v));
        } else {
            CommandTaskActions actions;actions.CallTransport(w->parent,w->v);
            task=dynamic_cast<CUnitCallTransport*>(w->thread.mTaskTop);
        }
        Show(task!=nullptr);
        if (!task) return false;
        Check(w->thread.mTaskTop==task && task->mResultOut==&w->parent.mResult);
        Show(Bits(task->mTime));
        for (auto* p:{&task->mStart,&task->mEnd}) {
            U words[7];std::memcpy(words,p,sizeof words);for (U x:words) Show(x);
        }
        return true;
    }
    int Execute() { return w->task->Execute(); }
    void Snapshot() {
        auto* task=w->task;
        Show(task->mUnknown24);Show(task->mBoarded);Show(task->mRetries);Show(w->u.mUnitVariable.mUnknown20);
        Show(w->thread.mTaskTop!=task);Show(w->p->mUsed);Show(w->p->mReserved);
    }
    bool Move() {
        if (w->thread.mTaskTop==w->task) return false;
        auto* move=dynamic_cast<CUnitMoveTask*>(w->thread.mTaskTop);
        Check(move && move->mParent==w->task);
        Show(Bits(move->mGoal.x));Show(Bits(move->mGoal.y));Show(Bits(move->mRadiusSquared));
        delete move;Check(w->thread.mTaskTop==w->task);
        return true;
    }
    void Approach(float d) { w->u.mVariable.mTransform28.position.x=2+d;w->v.mVariable.mTransform28.position.x=2; }
    void KillCarrier() { w->v.mVariable.mUnknown115=true; }
    void LoseMotion() { w->u.mUnitMotion=nullptr; }
    void Stop() { w->v.mUnitVariable.mUnknown20=0; }
    void Ready() { w->v.mUnitVariable.mUnknown20=0x800100;w->p->ActivatePending(); }
    void Drop(bool partial) {
        if (partial) w->task->mTime=7;
        delete w->task;Check(w->thread.mTaskTop==&w->parent);
    }
    void End() {
        Show(w->parent.mResult);Show(w->u.mUnitVariable.mUnknown20);Show(w->u.mVariable.mLayer);
        Show(w->u.mUnit77C.Get()==&w->v);Show(U(w->motion.mState));Show(w->p->mUsed);Show(w->p->mReserved);
        Show(w->p->HasPending(&w->u));Show(w->p->mPendingActive);
        w.reset();Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace cmdpickup
int main(int argc,char** argv) { return cmdpickup::Run<cmdpickup::Native>(argc,argv); }
