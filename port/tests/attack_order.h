#pragma once
#include "attack_driver.h"
#include "attackorder_fixture.h"
#include "../src/moho/CommandAttack.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/NavigationAgent.h"

namespace orders {
using namespace Moho;
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { return 1; }
};
struct Live : attackdriver::Native,CommandTaskFactory {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    CTaskStage commands;
    CTaskThread thread{&commands};
    Parent parent{&thread,&owner,&sim,nullptr};
    Live() : Native(lua) {
        Check(owner.CScriptObject::Attach(weapon.Table()));
        command.mVariable.mType=UNITCOMMAND_Attack;
        queue.mCommands.emplace_back(&command);
        owner.mNavigationAgent=&agent;owner.mUnitMotion=&motion;
        owner.mVariable.mTransform28.rotation={1,0,0,0};
        owner.mUnknown9AF=true;
        victim.mVariable.mLayer=LAYER_Land;victim.mConstant.mBlueprint=&rules.body;
        w->mEnabled=true;
        w->mTrajectoryClear=true;
        rules.body.mAI.mAttacker.mRequireFiringTrajectory=false;
    }
    void Target(const Order& d,U tick,bool ground) {
        auto p=d.Position(tick);
        victim.mVariable.mTransform28.position={p.x,p.y,p.z};
        victim.mVariable.mTransform44.position=victim.GetPosition();
        auto& t=command.mTarget;
        t.mType=ground?2:1;
        t.mEntity.Set(ground?nullptr:&victim);
        t.mPosition=victim.GetPosition();
        t.mMobile=d.mobile && !ground;
        t.mBone=-1;
    }
    void Begin(const Order& d) {
        Target(d,0,d.ground);
        command.mVariable.mType=d.formation?UNITCOMMAND_FormAttack:UNITCOMMAND_Attack;
        command.mUnknown14C=false;
        owner.mVariable.mLayer=d.flying?LAYER_Air:LAYER_Land;
        owner.mVariable.mTransform44.position=d.stationary ? owner.GetPosition():gpg::Vector3{};
        rules.body.mAI.mAttacker.mAttackAngle=d.angle;
        rules.body.mAir.mCanFly=d.flying;
        w->mAimReady=true;w->mHasFiringSolution=d.solution;
        w->mEnabled=true;
        w->mAimCounter=0;
        if (d.formation) FormAttack(parent,command.mTarget);
        else Attack(parent,command.mTarget,d.explicitWeapon?w:nullptr);
    }
    void Advance(const Order& d,U tick) {
        auto p=d.Position(tick);
        victim.mVariable.mTransform44.position=victim.GetPosition();
        victim.mVariable.mTransform28.position={p.x,p.y,p.z};
        if (tick==9 && d.i%4==2) {
            Target(d,tick,!d.ground);
            command.NotifyListeners();
        }
        if (tick==12) w->mHasFiringSolution=true;
        if (tick==15 && d.i%8==1) w->mEnabled=false;
        if (tick==18 && d.i%4!=0) victim.mVariable.mUnknown115=true;
        commands.Tick();
        army.stage.Tick();
        auto* active=thread.mTaskTop==&parent?nullptr:static_cast<CUnitAttackTargetTask*>(thread.mTaskTop);
        Show(active?U(active->mUnknown24):255);Show(thread.mPending);Show(thread.mWaiting);
        Show(parent.mResult);Show(command.mUnknown14C);Show(owner.HasState(UNITSTATE_Attacking));
        Show(a->mDesired.mType);Show(a->mEvent);Show(w->mTarget.mType);Show(w->mAimCounter);
        Show(Bits(agent.mHeading));Show(Bits(agent.mFacingX));Show(Bits(agent.mFacingZ));
        Events();
    }
    void End() {
        if (thread.mTaskTop!=&parent) delete thread.mTaskTop;
        if (thread.mWaiting) thread.StopWaiting();
        thread.mPending=0;
        Check(thread.mTaskTop==&parent);
        victim.mVariable.mUnknown115=false;
        Show(a->mDesired.mType);Show(w->mTarget.mType);Events();
    }
};
} // namespace orders
