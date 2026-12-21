#pragma once
#include "attack_order.h"
#include "guardcombat_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/CommandEscort.h"
#include "../src/moho/EntitySpatial.h"

namespace orders {
template<bool escort> struct Guard : Live {
    attackdriver::Army foe;
    CAiReconDBImpl recon;
    SpatialDB grid{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy occupancy{map,mask,mask,&grid};
    CCommandTask* guard=nullptr;
    CTaskThread* scan=nullptr;
    Guard() {
        rules.engineer=false;
        sim.mCommandTasks=this;sim.mOccupancy=&occupancy;
        foe.mConstant.mIndex=1;
        army.mVariable.mSets[ALLIANCE_Enemy].Add(1);
        army.mRecon=&recon;recon.mArmy=&army;
        blip.mPerArmy[0].mFlags=4;blip.mSource.Set(&victim);
        victim.mArmy=&foe;
        victim.mSpatial=std::make_unique<EntitySpatialState>();
        victim.mSpatial->entry=std::make_unique<SpatialEntry>(grid,0x100,&victim);
        engineer.mArmy=&army;engineer.mConstant.mBlueprint=&rules.body;
        engineer.mConstant.mEntity.value=0x81000005;
        engineer.mVariable.mTransform28.position=owner.GetPosition();
        engineer.mVariable.mTransform44=engineer.mVariable.mTransform28;
        owner.mVariable.mTransform44=owner.mVariable.mTransform28;
        command.mVariable.mType=escort?UNITCOMMAND_Escort:UNITCOMMAND_Guard;
        if (escort) engineer.mUnitMotion=&motion;
        command.mTarget=SCommandTarget(&engineer);
        bp.mTrackingRadius=1.5f;bp.mHeadingArcRange=180;
        w->mTargetPriorities.resize(1);
        w->mTargetPriorities[0].mSet.Add(0);
        auto& task=a->mTargetTasks.emplace_back(std::make_unique<CAcquireTargetTask>(a,w));
        scan=a->Stage().NewThread(task.get(),false);
    }
    ~Guard() {
        victim.mSpatial.reset();recon.mBlips.clear();army.mRecon=nullptr;
        command.mTarget={};
    }
    void Begin(const GuardOrder& d) {
        command.mUnknown14C=false;
        victim.mVariable.mUnknown60=d.VelocityScale(escort);
        owner.mVariable.mLayer=d.flying?LAYER_Air:LAYER_Land;
        rules.body.mAI.mAttacker.mAttackAngle=d.angle;
        rules.body.mAir.mCanFly=d.flying;
        rules.body.mAI.mGuardScanRadius=d.Radius();
        if (escort) {
            rules.body.mAI.mEscortDefendRadius=d.Radius();
            rules.body.mAI.mEscortFollowRadius=5;
            rules.body.mAI.mEscortInterruptRadius=10;
        }
        w->mAimReady=true;w->mHasFiringSolution=d.solution;w->mAimCounter=0;
        bp.mTargetCheckInterval=d.Interval();
        bp.mAutoInitiateAttackCommand=d.formation;
        bp.mAlwaysRecheckTarget=d.stationary;
        guard=escort?Escort(parent,command.mTarget):CommandTaskFactory::Guard(parent,command.mTarget);
        Check(guard && (escort?owner.EscortTarget():owner.GuardTarget())==&engineer);
    }
    void Advance(const GuardOrder& d,U tick) {
        sim.mTick=int(d.i*40+tick+10);
        auto p=d.Enemy(tick);
        auto& pos=victim.mVariable.mTransform28.position;
        victim.mVariable.mTransform44.position=pos;
        pos={p.x,p.y,p.z};
        if (!tick) victim.mVariable.mTransform44.position=pos;
        gpg::Vector3 ext{.5f,1,.5f};
        victim.mSpatial->entry->Update({pos-ext,pos+ext});
        recon.mBlips.clear();
        if (d.Visible(tick)) recon.mBlips.emplace(victim.GetId().value,&blip);
        victim.mVariable.mUnknown115=d.Dead(tick);
        w->mEnabled=d.Enabled(tick);
        if (tick==12) w->mHasFiringSolution=true;
        commands.Tick();
        army.stage.Tick();
        auto* active=static_cast<CCommandTask*>(thread.mTaskTop);
        Check(active==guard || dynamic_cast<CUnitAttackTargetTask*>(active));
        Show(guard->mUnknown24);Show(active!=guard?U(active->mUnknown24):255);
        Show(thread.mPending);Show(thread.mWaiting);Show(guard->mResult);
        Show(owner.HasState(escort?UNITSTATE_EscortBusy:UNITSTATE_GuardBusy));Show(owner.HasState(UNITSTATE_Attacking));
        Show(U(owner.mGuardState->targets.size()));Show(owner.mGuardState->scanTick);
        Show(scan->mPending);Show(scan->mWaiting);
        Show(a->mDesired.mType);Show(a->mEvent);Show(w->mTarget.mType);Show(w->mAimCounter);
        Events();
    }
    void End() {
        if (thread.mTaskTop!=guard) delete thread.mTaskTop;
        Check(thread.mTaskTop==guard);
        Live::End();
        Check(!owner.HasState(escort?UNITSTATE_Escorting:UNITSTATE_Guarding));
        Check(!owner.GuardTarget() && !owner.EscortTarget());
    }
};
} // namespace orders
