#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "guardtarget_fixture.h"

#include "../src/moho/AiBuilder.h"
#include "../src/moho/UnitMotion.h"

namespace guard {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory masks[4];
    U own,other;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    Rules(U self,U target) : own(self),other(target) {
        masks[1].mSet.Add(0);
        masks[2].mSet.Add(1);
        masks[3].mSet.Add(0);
        masks[3].mSet.Add(1);
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        auto group=Group(name);
        return masks[!!(group&own)+2*!!(group&other)];
    }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
static SOCellPos Cell(U v) { return {std::int16_t(v),std::int16_t(v>>16)}; }
struct Navigator : IAiNavigator {
    SOCellPos goal{};
    U status=0;
    SOCellPos GoalCell() const override { Show(0x64);return goal; }
    bool SetGoalXZ(const Vector2f& p,bool flag) override {
        Check(!flag);
        Show(0x63);Show(Bits(p.x));Show(Bits(p.y));return true;
    }
    void AbortMove(bool force) override { Show(0x80+force); }
    EAiNavigatorStatus GetStatus() const override { Show(0x62);return EAiNavigatorStatus(status); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool value) override { Show(0x90+value); }
    void SetMoving(bool) noexcept override { std::abort(); }
    bool IsMoving() const override { return false; }
    bool SetGoal(const NavigationGoal&,bool) override { std::abort(); }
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
    RUnitBlueprint bp{"guard",&rules},other{"guarded",&rules};
    Unit unit{&sim},target{&sim};
    CUnitMotion motion{unit},moving{target};
    CAiBuilderImpl builder;
    Attacker attack;
    Agent own,leader;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    CUnitCommand cmd[2];
    CUnitCommandQueue queue{&unit};
    STIMap map{32,32};
    EntityDB db;
    Navigator nav;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitGuardTask* task;
    static void Init() {}
    static void Finish() {}
    explicit Native(const Data& d) : rules(d.own,d.other) {
        sim.mCommandTasks=this;
        sim.mMap=&map;
        sim.mRules=&rules;
        sim.mEntities=&db;
        bp.mFootprint={3,2,1,0,0,0,0};
        other.mFootprint={5,4,1,0,0,0,0};
        bp.mAI.mAttacker.mNeedUnpack=d.unpack;
        bp.mAI.mRepairBeforeAttack=d.builder;
        other.mPhysics.mSkirtSizeX=d.w;
        other.mPhysics.mSkirtSizeZ=d.h;
        bp.mBlueprintOrdinal=0;
        other.mBlueprintOrdinal=1;
        other.mSizeY=0;
        unit.mConstant.mBlueprint=&bp;
        target.mConstant.mBlueprint=&other;
        unit.mVariable.mTransform28.position={d.x,2,d.z};
        target.mVariable.mTransform28.position={12,3,20};
        target.mVariable.mUnknown114=d.building;
        target.mUnitVariable.mUnknown20=d.upgrading?64:0;
        target.mBuilder=d.builder?&builder:nullptr;
        target.mUnitMotion=d.otherMoving?&moving:nullptr;
        unit.mUnitMotion=d.ownMoving?&motion:nullptr;
        unit.mNavigator=d.navigator?&nav:nullptr;
        unit.mAttacker=d.attacker?&attack:nullptr;
        unit.mUnitVariable.mUnknown20=d.immobile?2:0;
        unit.GetAttributes().mValues[18]=d.range;
        unit.mCommandQueue=&queue;
        unit.mUnitVariable.mPathMove=PMT_Air;
        unit.mUnknown9AF=d.bypass;
        unit.mNavigationAgent=&own;
        target.mNavigationAgent=d.tracking?&leader:nullptr;
        own.mRadius=d.radius;
        leader.mRadius=.5f;
        own.mSteering.mMaxSpeed=own.mSteering.mUnknown08=7;
        own.mSteering.mUnknown0C=1;
        leader.mSteering.mMaxSpeed=d.speed;
        own.mGoalCell=Cell(d.goal);
        leader.mGoalCell={18,14};
        leader.mDirection={d.dirX,d.dirZ};
        leader.mUnknown28=int(d.mode);
        group->mLeader=d.group==1?&own:d.group==2?&leader:nullptr;
        group->mFlags=d.group==4;
        if (d.group) own.mGroup=group;
        nav.goal=Cell(d.prior);
        nav.status=d.status;
        for (U i=0;i<d.count;++i) {
            cmd[i].mVariable.mType=UNITCOMMAND_Guard;
            queue.mCommands.emplace_back(&cmd[i]);
        }
        Set(d.point);
        task=static_cast<CUnitGuardTask*>(Guard(parent,cmd[0].mTarget));
        Check(task==thread.mTaskTop && task->mResultOut==&parent.mResult && task->mParent==&parent);
    }
    void Set(bool point) {
        auto& t=cmd[0].mTarget;
        t.mType=point?STITARGET_Position:STITARGET_Entity;
        t.mEntity.Set(point?nullptr:&target);
        t.mPosition={13.25f,1,10.5f};
        t.mBone=-1;
    }
    void Retarget(bool point) {
        Set(point);
        cmd[0].Notify(ECommandEvent(2));
    }
    void State() {
        Show(parent.mResult);
        Show(U(unit.mUnitVariable.mUnknown20));Show(U(unit.mUnitVariable.mUnknown20>>32));
        Show(cmd[0].First()!=nullptr);Show(unit.GuardTarget()==&target);
        Show(target.mGuards.mMembers.size());Show(unit.mUnknown9B2);
        Vec(&unit.mGuardState->position);
    }
    void Snapshot(float margin) {
        Show(task->mUnknown24);Show(task->mTarget.mType);
        Show(task->mFollow);Show(task->mFactory);Show(task->mEngineerFactory);Show(task->mEngineerTeam);
        Show(task->mFerryFactory);Show(task->mFerryTarget);Show(task->mWaitForBuild);
        Show(task->mGuarded.Get()==&target);Show(task->mCommand.Get()==&cmd[0]);
        Vec(&task->mPosition);Vec(&task->mReserved);
        auto goal=task->Goal();
        Vec(&goal);Vec(&task->mReserved);
        Show(task->Outside(margin));Show(task->DoneHelping());
        State();
    }
    void Move() {
        task->FollowMovement();
        Show(Bits(own.mHeading));Show(Bits(group->mState.mUnknown44));
        Show(Bits(own.mSteering.mMaxSpeed));Show(Bits(own.mSteering.mUnknown0C));Show(group->mFlags);
        Show(std::uint16_t(task->mLastCell.x)+65536u*std::uint16_t(task->mLastCell.z));
    }
    void Step(const Data& d,U n) {
        if (task->mEngineerFactory || task->mFerryFactory || task->mFerryTarget ||
            (d.own&rebuilder)) return;
        if (n%8==0) target.mVariable.mUnknown115=true;
        if (n%8==2) target.mUnknown1A1=true;
        if (n%8==4) target.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Attached;
        if (n%11==1) unit.SetGuardTarget(nullptr);
        if (n%5==0) task->mUnknown24=2;
        if (n%29==0) task->mUnknown24=6;
        Show(U(task->Execute()));
        Show(U(task->mUnknown24));Show(task->mGuarded.Get()==&unit);Show(task->mGuarded.Get()==&target);
        Vec(&task->mPosition);State();
        target.mVariable.mUnknown115=false;
        target.mUnknown1A1=false;
    }
    void Begin() { task->BeginWork();State(); }
    void Destroy() {
        delete task;
        Check(thread.mTaskTop==&parent);
        State();
        Show(Bits(own.mSteering.mMaxSpeed));Show(Bits(own.mSteering.mUnknown0C));Show(group->mFlags);
        queue.mCommands.clear();
    }
};
} // namespace guard
int main(int argc,char** argv) {
    return guard::Cases<guard::Native>(argc,argv);
}