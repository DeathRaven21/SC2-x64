#pragma once
#include "../src/moho/CommandTeleport.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdteleport_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdteleport {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    void AbortMove(bool force) override { Show(0x100+force); }
    EAiNavigatorStatus GetStatus() const override { return AINAVSTATUS_Idle; }
    bool GetSpeedThroughGoal() const override { return false; }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void SetMoving(bool on) noexcept override { Show(0x200+on); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct World {
    Sim sim;
    Unit unit{&sim},other{&sim};
    CUnitCommand cmd;
    CUnitCommandQueue queue{&unit};
    Agent agent;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    Navigator nav;
    CUnitMotion motion{unit};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitTeleportTask* task=nullptr;
    ~World() {
        Check(thread.mTaskTop==&parent);
        queue.mCommands.clear();
    }
};

struct Native : CommandTaskFactory {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Army army;
    RUnitBlueprint bp{"unit",&rules};
    STIMap map{16,16};
    unsigned char region[256]{},cost[256]{};
    PathGrid regions{16,16,{},region},costs{16,16,{},cost};
    PathGrids grids;
    std::unique_ptr<World> w;
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@teleport"));
        grids.regions.resize(6,&regions);grids.costs.resize(6,&costs);
        Check(map.SetPlayableArea({0,0,16,16}));
    }
    void Prepare(const Trial& d) {
        std::memset(region,1,sizeof region);
        std::memset(cost,d.mode==8?255:1,sizeof cost);
        w=std::make_unique<World>();
        auto& u=w->unit;
        auto& v=w->other;
        auto& s=w->sim;
        s.mLua=L;s.mMap=&map;s.mPathGrids=&grids;s.mTick=d.tick;
        for (auto* a:{&u,&v}) {
            a->mConstant.mBlueprint=&bp;a->mArmy=&army;
            lua_getglobal(L,a==&u?"actor":"source");
            Check(a->CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
        bp.mTransport.mTeleportTime=d.time;
        bp.mGeneral.mTeleportCooldown=d.cooldown;
        u.mVariable.mTransform28={{.25f,.5f,-.75f,1},{2,0,3}};
        u.mUnitVariable.mPathMove=EPathMoveType(d.path);
        u.mUnitVariable.mUnknown04[4]=int(d.previous);
        u.mUnitVariable.mUnknown20=d.immobile?2:0;
        u.GetAttributes().mValues[28]=d.range;
        u.mCommandQueue=&w->queue;
        w->queue.mCommands.emplace_back(&w->cmd);
        w->cmd.mUnknown14B=true;
        if (d.nav) u.mNavigator=&w->nav;
        if (d.motion) u.mUnitMotion=&w->motion;
        u.mNavigationAgent=&w->agent;
        w->agent.mCosts=&costs;w->agent.mRegions=&regions;
        w->agent.mPosition={2,0,3};w->agent.mCell={2,3};
        w->agent.mUnknown28=d.id%6;
        w->group->mUnknown58=d.bonus;w->group->mFlags=0x55;
        if (d.group) w->agent.mGroup=w->group;
    }
    void Begin(const Trial& d) {
        Prepare(d);
        auto& u=w->unit;auto& v=w->other;
        SCommandTarget target(gpg::Vector3{d.x,3.75f,d.z});
        w->task=static_cast<CUnitTeleportTask*>(Teleport(w->parent,target,d.self?u:v,u.GetTransform(),d.check));
        auto& t=*w->task;
        Check(t.mCommand==&w->cmd && t.mTarget==target && t.mResultOut==&w->parent.mResult);
        Check(t.mTeleporter.Get()==(d.self?&u:&v) && w->thread.mTaskTop==&t);
        Show(t.mCheckRange);Show(t.mSelf);Show(t.mDuration);
        Snapshot();
    }
    int State() { return w->task->mUnknown24; }
    void Snapshot() {
        auto& t=*w->task;
        Show(State());Show(t.mElapsed);Show(Cell(t.mCell.x,t.mCell.z));
        Show(w->unit.mUnitVariable.mUnknown20);Show(Bits(w->unit.mUnitVariable.mUnknown2C[3]));
        Show(w->cmd.mUnknown14B);Show(w->group->mFlags);
    }
    int Step() { int delay=w->task->Execute();Show(delay);Snapshot();return delay; }
    void Advance(int delay) { w->sim.mTick+=delay; }
    void Kill() { w->other.mVariable.mUnknown115=true; }
    void DestroySource() { w->other.mUnknown1A1=true; }
    void Release() { w->unit.mUnitVariable.mUnknown20&=~2LL; }
    void Unknown() { w->task->mUnknown24=7; }
    bool Moved() {
        auto* child=w->thread.mTaskTop;
        if (child==w->task) return false;
        auto* move=static_cast<CUnitMoveTask*>(child);
        Show(Bits(move->mGoal.x));Show(Bits(move->mGoal.y));Show(Bits(move->mRadiusSquared));
        delete move;
        return true;
    }
    void End() {
        delete w->task;
        auto& u=w->unit;
        Show(w->parent.mResult);Show(u.mUnitVariable.mUnknown20);Show(Bits(u.mUnitVariable.mUnknown2C[3]));
        Show(u.mUnitVariable.mUnknown04[4]);Show(w->motion.mUnknown90);
        for (float value:{w->motion.mDestination.x,w->motion.mDestination.y,w->motion.mDestination.z}) Show(Bits(value));
        Show(w->agent.mPositionFlags);Show(Cell(w->group->mLeaderCell.x,w->group->mLeaderCell.z));
        Finish();
    }
    void Finish() {
        Check(!w->other.IUnit::mWeakHead && !w->unit.IUnit::mWeakHead);
        w.reset();
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace cmdteleport
