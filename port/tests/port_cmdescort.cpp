#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandEscort.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdescort_fixture.h"

namespace escort {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char*) const override { return category; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Navigator : IAiNavigator {
    U status=0;
    void AbortMove(bool force) override { Show(0x80+force); }
    EAiNavigatorStatus GetStatus() const override { Show(0x62);return EAiNavigatorStatus(status); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool value) override { Show(0x90+value); }
    void SetMoving(bool) noexcept override { std::abort(); }
    bool IsMoving() const override { return false; }
    bool SetGoal(const NavigationGoal& goal,bool flag) override {
        Check(!flag);Show(0x63);GoalWords(&goal);return true;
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
    Army army;
    Rules rules;
    Sim sim;
    RUnitBlueprint bp{"escort",&rules},other{"escorted",&rules};
    Unit unit{&sim},target{&sim};
    CUnitMotion motion{unit},moving{target};
    Attacker attack;
    CUnitCommand cmd[2];
    CUnitCommandQueue queue{&unit};
    STIMap map{32,32};
    EntityDB db;
    Navigator nav;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitEscortTask* task;
    static void Init() {}
    static void Finish() {}
    explicit Native(const Data& d) {
        sim.mCommandTasks=this;
        sim.mRules=&rules;
        sim.mMap=&map;
        unit.mArmy=&army;
        sim.mEntities=&db;
        bp.mFootprint={3,2,1,0,0,0,0};
        other.mFootprint={5,4,1,0,0,0,0};
        bp.mAI.mAttacker.mNeedUnpack=d.unpack;
        bp.mAI.mEscortFollowRadius=d.range;
        bp.mAI.mEscortInterruptRadius=d.speed;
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
        target.mUnitMotion=d.otherMoving?&moving:nullptr;
        unit.mUnitMotion=d.ownMoving?&motion:nullptr;
        unit.mNavigator=d.navigator?&nav:nullptr;
        unit.mAttacker=d.attacker?&attack:nullptr;
        unit.mUnitVariable.mUnknown20=d.immobile?2:0;
        unit.GetAttributes().mCommandCaps=RULEUCC_Escort;
        unit.mCommandQueue=&queue;
        unit.mUnitVariable.mPathMove=PMT_Air;
        unit.mUnknown9AF=d.tracking;
        bp.mAir.mCanFly=!d.tracking;
        map.SetWater(true,0);
        map.SetPlayableArea({3,3,10,18});
        nav.status=d.status;
        for (U i=0;i<d.count;++i) {
            cmd[i].mVariable.mType=UNITCOMMAND_Escort;
            cmd[i].mVariable.mTarget.mPosition={12.f+.0005f*float(d.mode),0,20};
            queue.mCommands.emplace_back(&cmd[i]);
        }
        Set(d.point);
        task=static_cast<CUnitEscortTask*>(CreateTask(&parent,unit,cmd[0]));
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
        Show(cmd[0].First()!=nullptr);Show(unit.EscortTarget()==&target);
        Show(target.mEscorts.mMembers.size());Show(unit.mUnknown9B2);
        Vec(&unit.mGuardState->escortPosition);
    }
    void Snapshot(float margin) {
        Show(task->mUnknown24);Show(task->mTarget.mType);
        Show(task->mFollow);Show(task->mWaitForBuild);
        Show(task->mEscorted.Get()==&target);Show(task->mCommand.Get()==&cmd[0]);
        Vec(&task->mPosition);Vec(&task->mReserved);
        auto goal=task->Goal();
        Vec(&goal);Vec(&task->mReserved);
        Show(task->Outside(margin));Show(task->DoneHelping());
        Show(task->MatchesEscortPosition(target));
        Show(task->InArea(NavigationGoal({7,3,19,14},{})));
        State();
    }
    void Move() {
        task->FollowMovement();
        GoalWords(&task->mLastGoal);
    }
    void Step(U n) {
        if (n%8==0) target.mVariable.mUnknown115=true;
        if (n%8==2) target.mUnknown1A1=true;
        if (n%8==4) target.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Attached;
        if (n%11==1) unit.SetEscortTarget(nullptr);
        if (n%5==0) task->mUnknown24=2;
        if (n%29==0) task->mUnknown24=6;
        Show(U(task->Execute()));
        Show(U(task->mUnknown24));Show(task->mEscorted.Get()==&unit);Show(task->mEscorted.Get()==&target);
        Vec(&task->mPosition);State();
        target.mVariable.mUnknown115=false;
        target.mUnknown1A1=false;
    }
    void Begin() { task->BeginWork();State(); }
    void Destroy() {
        delete task;
        Check(thread.mTaskTop==&parent);
        State();
        queue.mCommands.clear();
    }
};
} // namespace escort
int main(int argc,char** argv) {
    return escort::Cases<escort::Native>(argc,argv);
}