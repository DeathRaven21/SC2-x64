#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandAttack.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdattack_fixture.h"

#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace attack {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory direct,empty;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        return !std::strcmp(name,"DIRECTFIRE")?direct:empty;
    }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    U status=0;
    gpg::Vector3 goal{};
    bool SetGoalXYZ(const gpg::Vector3& p,bool flag) override {
        Check(!flag);Show(0x63);Vec(&p);goal=p;return true;
    }
    void Track(Entity* e) override { Check(e);Show(0x64); }
    gpg::Vector3 CurrentGoal() const override { Show(0x65);return goal; }
    void AbortMove(bool force) override { Show(0x80+force); }
    EAiNavigatorStatus GetStatus() const override { Show(0x62);return EAiNavigatorStatus(status); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void SetMoving(bool v) noexcept override { Show(0x90+v); }
};
struct Attacker : IAiAttacker {
    const Data& d;
    SCommandTarget desired;
    UnitWeapon w;
    explicit Attacker(const Data& data) : d(data) {}
    bool UsesMeleeRange() const override { return d.peer; }
    unsigned WeaponCount() const override { return 1; }
    UnitWeapon* WeaponAt(unsigned i) const override { Check(!i);return const_cast<UnitWeapon*>(&w); }
    void SetDesiredTarget(const SCommandTarget& t) override { Show(0x70+t.mType);desired=t; }
    const SCommandTarget& DesiredTarget() const override { return desired; }
    void ResetEvent() override { Show(0x75); }
    void OnHaltFire() override { Show(0x76); }
    bool InRange(const UnitWeapon* gun,const SCommandTarget&) const override {
        Show(0xa0+!!gun);return gun && d.inRange;
    }
    bool InHoverRange(const SCommandTarget&) const override { Show(0xa2);return d.inHover; }
    bool TooClose(const SCommandTarget&) const override { Show(0xa3);return d.close; }
    bool TrajectoryClear(UnitWeapon&,const SCommandTarget&) const override { Show(0xa4);return d.clear; }
    bool BeyondGuardRadius(const SCommandTarget&) const override { Show(0xa5);return d.late; }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskFactory {
    Rules rules;
    Sim sim;
    RUnitBlueprint bp{"own",&rules},other{"other",&rules};
    RWeaponBlueprint wp{"w",&rules},peerBp{"peer",&rules};
    Unit unit{&sim},target{&sim},peer{&sim};
    CUnitMotion motion{unit};
    Attacker a,b;
    Agent agent,guarded;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    CUnitCommand cmd,link;
    CUnitCommandQueue queue{&unit};
    STIMap map{32,32};
    EntityDB db;
    Navigator nav;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitAttackTargetTask* task=nullptr;
    static void Init() {}
    static void Finish() {}
    explicit Native(const Data& d) : a(d),b(d) {
        if (!d.i) {
            CUnitAttackTargetTask blank;
            Check(blank.mTarget.mType==STITARGET_Entity && blank.mTarget.mBone==-1 && blank.mFirst);
            Check(!blank.mFormation && !blank.mMobile && !blank.mTarget.mEntity.Get());
            Vec(&blank.mPosition);
        }
        sim.mCommandTasks=this;sim.mMap=&map;sim.mRules=&rules;sim.mEntities=&db;
        if (d.direct) rules.direct.mSet.Add(0);
        bp.mFootprint={3,2,1,0,0,0,0};
        bp.mAI.mAttacker.mNeedUnpack=d.unpack;
        bp.mAI.mGuardReturnRadius=9;bp.mAI.mEscortDefendRadius=10;
        bp.mAir.mCanFly=d.canFly;bp.mAir.mHoverOverAttack=d.hover;bp.mAir.mEngageDistance=d.engage;
        bp.mBlueprintOrdinal=0;other.mBlueprintOrdinal=1;other.mSizeY=0;
        unit.mConstant.mBlueprint=&bp;target.mConstant.mBlueprint=&other;peer.mConstant.mBlueprint=&bp;
        unit.mVariable.mTransform28.position={d.x,2,d.z};
        target.mVariable.mTransform28.position={12,3,20};
        target.mVariable.mLayer=LAYER_Land;
        unit.mVariable.mLayer=d.airborne?LAYER_Air:LAYER_Land;
        unit.mUnitMotion=d.motion?&motion:nullptr;
        unit.mNavigator=d.nav?&nav:nullptr;
        unit.mAttacker=d.attacker?&a:nullptr;peer.mAttacker=&b;
        unit.mUnitVariable.mUnknown20=d.unlock?2:0;
        unit.GetAttributes().mFireState=d.hold?FIRESTATE_HoldGround:FIRESTATE_ReturnFire;
        unit.mCommandQueue=&queue;unit.mUnknown9AF=d.bypass;
        unit.mNavigationAgent=&agent;
        agent.mSteering.mDistanceSquared=d.brake*d.brake;
        agent.mMotionFlags=d.group==1 || d.inRange;
        if (d.group) agent.mGroup=group;
        group->mUnknown58=d.limit;group->mState.mGoalCell={16,16};group->mPlacementFlags=d.group==3;
        nav.status=d.status;
        wp.mMaxRadius=d.weapon;peerBp.mMaxRadius=d.peerRange;
        a.w.mUnit=&unit;a.w.mSim=&sim;a.w.mBlueprint=&wp;a.w.mEnabled=d.gun;
        a.w.mAttributes.SetMaxRadius(d.weapon);a.w.mFlags7C=127;
        b.w.mUnit=&peer;b.w.mSim=&sim;b.w.mBlueprint=&peerBp;b.w.mEnabled=true;b.w.mFlags7C=127;
        cmd.mVariable.mType=EUnitCommandType(d.order);
        queue.mCommands.emplace_back(&cmd);
        Entity* members[]{&unit,&peer};
        cmd.mUnits.mMembers.InsertRange(cmd.mUnits.mMembers.end(),members,members+1+d.peer);
        if (d.linked) {
            cmd.mLinked.emplace_back(&link);
            link.mUnknown14C=d.late;
        }
        switch (d.refuse) {
        case 1: target.mUnitVariable.mUnknown20=1ll<<48;break;
        case 2: target.mVariable.mUnknown18=2;break;
        case 3: unit.mGuardState->escortPosition={1,1,1};break;
        case 4: unit.mEscortTarget.Set(&target);break;
        case 5: case 6: case 7:
            unit.mUnitVariable.mUnknown20|=1ll<<32;
            unit.mGuardState->position={18,1,19};unit.mGuardTarget.Set(&target);
            guarded.mUnknown28=d.refuse==5 ? 1:2;
            target.mNavigationAgent=&guarded;
            target.mVariable.mUnknown1C[0]=1;target.mVariable.mUnknown1C[1]=d.refuse==6?2:1;break;
        }
        Set(d.point,d.mobile);
        task=static_cast<CUnitAttackTargetTask*>(d.formed?FormAttack(parent,cmd.mTarget):Attack(parent,cmd.mTarget,nullptr));
        Check(task==thread.mTaskTop && task->mResultOut==&parent.mResult && task->mParent==&parent);
    }
    void Set(bool point,bool mobile) {
        auto& t=cmd.mTarget;
        t.mType=point?STITARGET_Position:STITARGET_Entity;
        t.mPosition={13.25f,1,10.5f};t.mMobile=mobile;t.mEntity.Set(point?nullptr:&target);
    }
    void State() {
        Show(0xee);
        Show(U(parent.mResult));Show(U(task->mUnknown24));
        Show(task->mCommand==&cmd);Show(cmd.mUnknown14C);
        Show(task->Listener<ECommandEvent>::Subscribed());
        Show(task->Listener<EAiAttackerEvent>::Subscribed());
        Show(unit.HasState(UNITSTATE_Attacking));Show(thread.mPending);Show(thread.mWaiting);
        Show(task->mMobile);Show(task->mFormation);Show(task->mFirst);
        Show(task->mTarget.mType);Show(task->mTarget.mEntity.Get()==&target);Show(a.desired.mType);
        Vec(&task->mPosition);
    }
    void Run(const Data&) {
        for (int i=0;i<3;++i) {
            int result=task->Execute();Show(U(result));
            if (result!=0) break;
        }
    }
    void Measure(const Data& d) {
        if (!task->mCommand) task->Begin();
        Show(Bits(task->AttackRange()));
        Show(task->Within(d.limit));Show(task->RememberTarget());
        task->mFirst=d.first;
        Show(task->Approach());
        task->FollowTarget();
        Show(task->AssignTarget(task->mTarget));
        Show(task->AssignTarget(task->mTarget));
        if (d.i%17==0) {
            target.mVariable.mUnknown115=true;
            Show(task->RememberTarget());Show(task->Within(d.limit));
        }
        if (d.i%13==0) {
            wp.mIsMelee=true;
            Show(HasMeleeWeapon(unit));
        }
    }
    void Events(const Data& d) {
        task->mUnknown24=(d.i/10)%7;
        thread.mPending=19;
        thread.StartWaiting();
        task->OnEvent(EAiAttackerEvent(d.event));
    }
    void Retarget(const Data& d) {
        target.mVariable.mUnknown115=false;
        Set(d.late,!d.mobile);thread.mPending=27;
        cmd.NotifyListeners();
        if (d.i%11==0) task->OnEvent(EAiAttackerEvent(4));
    }
    void Destroy() {
        delete task;
        Check(thread.mTaskTop==&parent);
        Show(unit.HasState(UNITSTATE_Attacking));Show(a.desired.mType);
        queue.mCommands.clear();
    }
};
} // namespace attack
int main(int argc,char** argv) {
    return attack::Cases<attack::Native>(argc,argv);
}
