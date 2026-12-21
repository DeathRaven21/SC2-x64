#include "command_map.h"
#include "cmdmelee_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/CommandMeleeAttack.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace melee {
using namespace Moho;
struct Script { ScriptState vm; };
struct Fighter : IAiAttacker {
    UnitWeapon w;
    SCommandTarget t;
    bool UsesMeleeRange() const override { return true; }
    unsigned WeaponCount() const override { return 1; }
    UnitWeapon* WeaponAt(unsigned i) const override { Check(!i);return const_cast<UnitWeapon*>(&w); }
    void SetDesiredTarget(const SCommandTarget& value) override { Show(0x80+value.mType);t=value; }
    const SCommandTarget& DesiredTarget() const override { return t; }
    void ResetEvent() override { Show(0x83); }
    void AssignFocus(Entity* e) override { Check(e);Show(0x84); }
};
struct Nav : IAiNavigator {
    Vector3 goal{};
    U status=0;
    bool SetGoal(const NavigationGoal& g,bool flag) override {
        Check(!flag);Show(0x61);Cell(g.area.x0,g.area.y0);return true;
    }
    void AbortMove(bool force) override { Check(force);Show(0x62); }
    void SetMoving(bool v) noexcept override { Show(0x63+v); }
    void Track(Entity* e) override { Check(e);Show(0x65); }
    Vector3 CurrentGoal() const override { return goal; }
    EAiNavigatorStatus GetStatus() const override { return EAiNavigatorStatus(status); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Live : Script,destination::Native,CommandTaskFactory {
    Unit& u=units[0];
    RWeaponBlueprint blade{"blade",&rules};
    Army foe;
    CAiReconDBImpl recon;
    ReconBlip blip;
    Fighter fighter;
    Nav navigators[actors];
    CUnitMotion motion{u};
    CUnitCommand cmd;
    CUnitCommandQueue queue{&u};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&u,&sim,nullptr};
    CUnitMeleeAttackTargetTask* task=nullptr;
    Live() {
        army.mRecon=&recon;army.mVariable.mSets[ALLIANCE_Enemy].Add(1);
        foe.mConstant.mIndex=1;
        blade.mIsMelee=true;
        auto& w=fighter.w;
        w.mSim=&sim;w.mUnit=&u;w.mBlueprint=&blade;w.mFlags7C=127;w.mEnabled=true;
        u.mCommandQueue=&queue;u.mAttacker=&fighter;
        auto* L=vm.Get();
        Check(!vm.Run(source,"@melee"));
        lua_getglobal(L,"actor");
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        for (U j=0;j<actors;++j) units[j].mConstant.mEntity.value=j;
    }
    void Start(const Trial& d) {
        Begin(d);
        rules.rebuilding=d.n%7==2;
        bp.mAI.mGuardScanRadius=d.range;
        u.mNavigator=navigators;
        u.mUnknown9B2=false;
        navigators[0].status=d.n%3;
        recon.mBlips.clear();
        for (U j=1;j<actors;++j) {
            auto& v=units[j];
            v.mPendingCoords={{1,0,0,0},d.actor[j].p};
            v.mArmy=d.Enemy(j)?&foe:&army;
            if (d.Seen(j)) recon.mBlips.emplace(j,&blip);
            v.mUnitMotion=d.actor[j].moving?&motion:nullptr;
            v.mNavigator=navigators+j;
            v.mAttacker=d.Melee(j)?&fighter:nullptr;
            v.mUnitVariable.mUnknown20=d.Attacking(j)?8:0;
            v.mBuildTarget.Set(d.Engaged(j)?&u:nullptr);
            navigators[j].goal=d.actor[j].p+Vector3{1,0,-1};
        }
        cmd.mVariable.mType=d.group?UNITCOMMAND_FormAttack:UNITCOMMAND_Attack;
        cmd.mUnknown14C=false;cmd.mTarget.mType=d.ground?2:1;
        cmd.mTarget.mEntity.Set(d.ground?nullptr:&units[d.selected]);
        cmd.mTarget.mMobile=d.mobile;cmd.mTarget.mPosition=d.point;
        queue.mCommands.emplace_back(&cmd);
        if (d.multistep) queue.mCommands.emplace_back(&cmd);
        if (!d.n) {
            CUnitMeleeAttackTargetTask blank;
            Check(blank.mTarget.mType==1 && blank.mTarget.mBone==-1 && blank.mFirst);
            Cell(blank.mCell.x,blank.mCell.z);
        }
        task=dynamic_cast<CUnitMeleeAttackTargetTask*>(d.group ?
            FormAttack(parent,cmd.mTarget):CommandTaskFactory::Attack(parent,cmd.mTarget,nullptr));
        Check(task && thread.mTaskTop==task && task->mParent==&parent);
        Show(task->Execute());
        if (!task->mCommand) task->Begin();
        task->mUnknown24=3;
        Show(task->Execute());
        Show(task->Execute());
    }
    void Measure(const Trial& d) {
        Show(task->WithinScanRadius());
        task->FollowTarget();
        task->RememberTarget();
        auto cell=FootprintCell(*u.GetFootprint(),u.GetPosition());
        task->mCell=cell;
        Show(task->TouchesTarget());
        Show(InSameFootprintCell(u,d.point));
        bool found;
        auto* target=task->PickTarget(found);
        Show(target ? target->GetId().value:0);Show(found);
        Cell(task->mCell.x,task->mCell.z);
    }
    void Choose(const Trial& d) {
        task->mUnknown24=2;
        Show(task->Execute());
        if (task->mUnknown24==5) {
            Show(task->TouchesTarget());
            if (d.n%2==0)
                u.mVariable.mTransform28.position=u.GetFootprint()->Center(*sim.mMap,task->mCell);
            Show(task->Execute());
            if (task->mUnknown24==6) Show(task->Execute());
        } else if (task->mUnknown24==7) {
            Show(task->Execute());
            Show(task->Execute());
        }
    }
    void Snapshot() {
        Show(0xee);Show(task->mUnknown24);Show(task->mMobile);Show(task->mFormation);
        Show(task->mReserved);Show(task->mFirst);Show(task->mTarget.mType);
        auto* e=task->mTarget.mEntity.Get();
        Show(e?e->mConstant.mEntity.value:0);
        Show(parent.mResult);Show(thread.mWaiting);Show(thread.mPending);
        Show(task->Listener<EAiAttackerEvent>::Subscribed());
        Show(task->Listener<ECommandEvent>::Subscribed());
        Show(u.HasState(UNITSTATE_Attacking));Show(u.mUnknown9B2);
        e=u.mBuildTarget.Get();Show(e?e->mConstant.mEntity.value:0);
        Cell(task->mCell.x,task->mCell.z);
        auto r=u.mReservedArea;
        Cell(r.x0,r.y0);Cell(r.x1,r.y1);Point(task->mPosition);
    }
    void Events(const Trial& d) {
        thread.mPending=13;thread.StartWaiting();
        if (d.invalid) task->mTarget=SCommandTarget(static_cast<Entity*>(nullptr));
        task->OnEvent(EAiAttackerEvent(d.event));
        Snapshot();
        task->OnEvent(ECommandEvent(d.n%2));
        if (thread.mWaiting) thread.StopWaiting();
        thread.mPending=0;
    }
    void End() {
        delete task;
        Check(thread.mTaskTop==&parent);
        Show(u.HasState(UNITSTATE_Attacking));Show(u.mUnknown9B2);Show(fighter.t.mType);
        Check(!u.mBuildTarget.Get());
        auto* L=vm.Get();
        lua_getglobal(L,"hits");Show(U(lua_tonumber(L,-1)));lua_pop(L,1);
        queue.mCommands.clear();
    }
    ~Live() {
        recon.mBlips.clear();u.mCommandQueue=nullptr;
        for (auto& v:units) { v.mNavigator=nullptr;v.mAttacker=nullptr;v.mUnitMotion=nullptr; }
    }
};
} // namespace melee
int main(int argc,char** argv) { return melee::Run<melee::Live>(argc,argv); }
