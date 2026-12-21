#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandPatrol.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdpatrol_fixture.h"

namespace patrol {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"PATROLHELPER"));Show(0xaa);
        return category;
    }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    bool success;
    explicit Navigator(bool ok) : success(ok) {}
    void AbortMove(bool force) override { Show(0x80+force); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool value) override { Show(0x90+value); }
    void SetMoving(bool on) noexcept override { Show(0x300+on+2*bool(First())); }
    bool IsMoving() const override { Show(0x500);return false; }
    bool SetGoal(const NavigationGoal& g,bool flag) override {
        Check(!flag);Show(0x400);Goal(&g);return success;
    }
};
struct Attacker : IAiAttacker {
    unsigned WeaponCount() const override { Show(0x70);return 0; }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetDesiredTarget(const SCommandTarget& t) override {
        Check(!t.mType && !t.mEntity.Get() && t.mBone==-1 && !t.mMobile);
        Show(0x60);
    }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskFactory {
    Rules rules;
    Sim sim;
    RUnitBlueprint bp{"patrol",&rules};
    Unit unit{&sim};
    Agent agent;
    Attacker attack;
    CUnitCommand cmd[2];
    CUnitCommandQueue queue{&unit};
    STIMap map{32,32};
    EntityDB db;
    Navigator nav;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitPatrolTask* task;
    static void Init() {}
    static void Finish() {}
    explicit Native(const Data& d) : nav(d.success) {
        sim.mCommandTasks=this;
        sim.mMap=&map;
        sim.mRules=&rules;
        sim.mEntities=&db;
        bp.mFootprint={3,2,1,0,0,0,0};
        bp.mAltFootprint={1,5,1,0,0,0,0};
        bp.mAI.mAttacker.mNeedUnpack=d.unpack;
        bp.mAI.mGuardScanRadius=d.scan;
        bp.mBlueprintOrdinal=37;
        unit.mConstant.mBlueprint=&bp;
        unit.mVariable.mTransform28.position={d.x,2,d.z};
        unit.mVariable.mUnknown117=d.alt;
        unit.mNavigationAgent=d.agent?&agent:nullptr;
        agent.mUnknown28=int(d.agentMode);
        unit.mNavigator=d.navigator?&nav:nullptr;
        unit.mAttacker=d.attacker?&attack:nullptr;
        unit.mUnitVariable.mUnknown20=(d.immobile?2:0)|(d.terminate?1u<<26:0);
        unit.mGuardState->goalMargin=d.margin;
        unit.mGuardState->position.x=70;
        unit.mCommandQueue=&queue;
        queue.mLastType=EUnitCommandType(d.prior);
        for (U i=0;i<2;++i) {
            cmd[i].mVariable.mType=EUnitCommandType(i?d.last:d.current);
            cmd[i].mTarget.mType=STITARGET_Position;
            cmd[i].mTarget.mPosition={i?20.125f:9.5f,0,i?4.5f:10.f};
            if (i<d.count) queue.mCommands.emplace_back(&cmd[i]);
        }
        NavigationGoal area({8,8,12,14},{9,10,10,12});
        area.layer=LAYER_Seabed;
        task=static_cast<CUnitPatrolTask*>(d.form?FormPatrol(parent,area):Patrol(parent,area,d.aggressive));
    }
    void CheckStart() {
        Check(task==thread.mTaskTop && task->mResultOut==&parent.mResult);
        Check(task->mParent==&parent && !task->mCommand);
        Snapshot();
    }
    void State() {
        Show(parent.mResult);Show(thread.mWaiting);Show(thread.mPending);
        Show(U(unit.mUnitVariable.mUnknown20));Show(Bits(unit.mGuardState->position.x));
        Show(nav.First()!=nullptr);Show(cmd[0].First()!=nullptr);Show(!db.mEntitySets.Empty());
    }
    void Snapshot() {
        Show(task->mUnknown24);Show(task->mTicks);Show(Bits(task->mDistanceSquared));
        Show(task->mNavigating);Show(task->mDone);Show(task->mAggressive);
        Goal(&task->mGoal);
        Show(task->WithinGoal());
        if (task->mCommand) {
            Check(task->mCommand==&cmd[0]);
            U words[15];std::memcpy(words,&task->mBox,sizeof words);
            for (U x:words) Show(x);
        }
        State();
    }
    void Step() { Show(task->Execute());Snapshot(); }
    void NewCommand() {
        cmd[0].mTarget.mPosition.x=17.25f;
        cmd[0].Notify(ECommandEvent(2));Snapshot();
    }
    void Event(U id) {
        thread.mPending=7;
        thread.StartWaiting();
        nav.Notify(EAiNavigatorEvent(id));Snapshot();
    }
    void UnknownState() { task->mUnknown24=4;Step(); }
    void Destroy() {
        delete task;
        Check(thread.mTaskTop==&parent);
        State();
        queue.mCommands.clear();
    }
};
} // namespace patrol
int main(int argc,char** argv) {
    return patrol::Cases<patrol::Native>(argc,argv);
}
