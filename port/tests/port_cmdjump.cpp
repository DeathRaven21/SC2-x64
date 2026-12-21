#include "../src/moho/CommandJump.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdjump_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdjump {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Planner : NavigationGroupPlanner {
    void ChangeAgentLayer(NavigationAgent&,unsigned n) override { Show(0x600+n); }
};
struct Navigator : IAiNavigator {
    bool idle=false;
    void AbortMove(bool force) override { Show(0x100+force+2*bool(First())); }
    EAiNavigatorStatus GetStatus() const override {
        Show(0x300);return idle?AINAVSTATUS_Idle:AINAVSTATUS_Steering;
    }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void SetMoving(bool on) noexcept override { Show(0x200+on+2*bool(First())); }
    bool SetGoalXYZ(const gpg::Vector3& p,bool force) override {
        Show(0x400+force+2*bool(First()));Vector(p.x,p.y,p.z);return false;
    }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskFactory {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Sim sim;
    RUnitBlueprint bp{"unit",&rules};
    std::vector<std::unique_ptr<RAbilityBlueprint>> abilities;
    Unit unit{&sim};
    CUnitCommand command;
    Agent agent;
    Planner planner;
    Navigator nav;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    CUnitMotion motion{unit};
    PathGrid costs,regions;
    PathGrids grids;
    STIMap map{32,32};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitJumpTask* task;
    explicit Native(const Input& d) {
        CScriptObject::Register(L);
        Check(!vm.Run(source,"@fixture"));
        lua_getglobal(L,"actor");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        unit.mConstant.mBlueprint=&bp;
        unit.mNavigator=d.navigator?&nav:nullptr;
        unit.mUnitMotion=&motion;
        unit.mNavigationAgent=&agent;
        sim.mWaterChecks=d.water;
        sim.mMap=&map;map.SetWater(d.water,5.25f);
        sim.mPathGrids=&grids;
        sim.mGroupPlanner=&planner;
        costs={32,32,{},d.costs};regions={32,32,{},d.regions};
        grids.regions.assign(6,&regions);grids.costs.assign(6,&costs);
        group->mUnknown58=d.bonus;
        if (d.bonus) agent.mGroup=group;
        agent.mCosts=d.hasCosts?&costs:nullptr;agent.mRegions=&regions;
        agent.mTag=B(d.start);
        bp.mPhysics.mMaxSpeed=d.speed;
        bp.mGeneral.mJumpCooldown=d.cooldown;
        bp.mNavigation.mCostFieldCategory=RULEUCF_Medium;
        auto& data=unit.mUnitVariable;
        data.mAttributes.mValues[27]=d.range;data.mAttributes.mValues[2]=d.factor;
        data.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(d.caps);
        data.mMovement=ERuleBPUnitMovementType(d.movement);
        data.mPathMove=EPathMoveType(d.start);
        unit.mVariable.mLayer=ELayer(d.layer);data.mUnknown04[3]=int(d.previous);
        Advance(d.tick);
        command.mUnknown14B=true;
        data.mAbilities.resize(d.count);
        for (U j=0;j<d.count;++j) {
            auto& bp=*abilities.emplace_back(std::make_unique<RAbilityBlueprint>("ability",&rules));
            bp.mResourceId.mName=Name(j);
            data.mAbilities[j].mBlueprint=&bp;
            data.mAbilities[j].mEnabled=(d.enabled>>j)&1;
        }
        Position(d.pos);
        task=static_cast<CUnitJumpTask*>(Jump(parent,command,{d.dest.x,d.dest.y,d.dest.z}));
        Check(thread.mTaskTop==task && task->mParent==&parent && task->mCommand.Get()==&command);
    }
    void Advance(U tick) { sim.mTick=tick; }
    void Position(Point p) {
        unit.mVariable.mTransform28.position=agent.mPosition={p.x,p.y,p.z};
        agent.mCell={std::int16_t(p.x),std::int16_t(p.z)};
    }
    Point Destination() const { auto p=task->mDestination;return {p.x,p.y,p.z}; }
    void Land(U layer) { unit.mVariable.mLayer=ELayer(layer); }
    void Idle() { nav.idle=true; }
    void State() {
        Show(parent.mResult);Show(thread.mPending);Show(thread.mWaiting);
        Show(nav.First()!=nullptr);Show(command.mUnknown14B);Show(command.mWeakHead!=nullptr);
        auto& data=unit.mUnitVariable;
        Show(U(data.mUnknown20));Show(U(data.mUnknown20>>32));Show(unit.mVariable.mLayer);
        Show(data.mMovement);Show(data.mPathMove);Show(data.mAttributes.mCommandCaps);Show(data.mUnknown04[3]);
        Show(data.mFlags68[5]);Show(unit.mVariable.mUnknown116);Show(unit.mVariable.mUnknown117);
        Show(Bits(motion.mVerticalOffset));Show(Bits(motion.mJumpHeight));Show(Bits(motion.mVerticalSpeed));
        Show(motion.mTargetLayer);Show(U(motion.mVertical));Show(motion.mUnknown90);
        Show(agent.mTag);Show(agent.mFlagsA0);Show(agent.mPositionFlags);
        Show(Cell(agent.mCell.x,agent.mCell.z));Show(Cell(agent.mPreviousCell.x,agent.mPreviousCell.z));
        Vector(agent.mPosition.x,agent.mPosition.z,agent.mPosition.y);
        for (auto& item:data.mAbilities) Show(item.mEnabled);
    }
    void Snapshot() {
        Show(task->mUnknown24);
        auto p=task->mDestination;
        Vector(p.x,p.y,p.z);Show(Bits(task->mDistance));Show(task->mStillTicks);
        p=task->mPreviousPosition;Vector(p.x,p.y,p.z);
        Show(task->mSavedCaps);Show(task->mMovement);
        Show(task->mAirborne);Show(task->mRestore);Show(task->mAbilities.size());
        for (auto& item:task->mAbilities)
            std::printf(" [%s:%u]",item.mAbilityId.c_str(),U(item.mEnabled));
        State();
    }
    void Event(U index) {
        thread.mPending=7;thread.StartWaiting();
        nav.Notify(EAiNavigatorEvent(index));Snapshot();
    }
    int Step() { int r=task->Execute();Show(r);Snapshot();return r; }
    void Repeat(int n) { while(n--) Check(task->Execute()==1); }
    void UnrecognizedState() { task->mUnknown24=7;Step(); }
    void Destroy(const Input& d) {
        unit.mVariable.mUnknown115=d.dead;
        auto& caps=unit.GetAttributes().mCommandCaps;
        caps=ERuleBPUnitCommandCaps(caps|(1<<12));
        if (d.count) unit.mUnitVariable.mAbilities[0].mEnabled=true;
        delete task;
        Check(thread.mTaskTop==&parent);State();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace cmdjump
int main(int argc,char** argv) { return cmdjump::Run<cmdjump::Native>(argc,argv); }
