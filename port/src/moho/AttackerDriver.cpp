#include "AiAttackerImpl.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandQueue.h"
#include "DrawMath.h"
#include "GameRules.h"
#include "InstanceCounter.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
InstanceCounter drivers{"class Moho::LAiAttackerImpl"};

bool Beyond(gpg::Vector3 a,gpg::Vector3 b,float radius) {
    auto v=a-b;
    return draw::Sqrt(v.z*v.z+v.y*v.y+v.x*v.x)>radius;
}

bool UnseenBlip(const Unit& unit,const CAiTarget& t) {
    auto* e=t.mEntity.Get();
    if (!e || unit.HasUnitMotion()) return false;
    auto* b=e->AsBlip();
    if (!b) return false;
    unsigned index=unit.ArmyIndex();
    return index>=b->mPerArmy.size() || !(b->mPerArmy[index].mFlags&31);
}
} // namespace

LAiAttackerImpl::LAiAttackerImpl(CAiAttackerImpl* attacker)
    : CTask(nullptr),mAttacker(attacker) { drivers.Update(1); }
LAiAttackerImpl::~LAiAttackerImpl() { drivers.Update(-1); }
int LAiAttackerImpl::InstanceCount() { return drivers.Update(0); }
int LAiAttackerImpl::Execute() {
    if (mAttacker->AttackEnabled()) {
        ScopedWeakPtr<CScriptObject> alive(mAttacker);
        auto* attacker=mAttacker;
        attacker->UpdateDesiredTarget();
        if (alive.Get()) attacker->mStage.Tick();
    }
    return 1;
}

CAiAttackerImpl::CAiAttackerImpl(Unit& unit) : mUnit(&unit),mEnabled(true) {
    auto* brain=unit.mArmy ? unit.mArmy->GetBrain():nullptr;
    auto* stage=brain ? brain->mTaskStages[2]:nullptr;
    if (!stage) throw std::logic_error("unit attacker requires an army attack stage");
    auto driver=std::make_unique<LAiAttackerImpl>(this);
    mThread.Set(stage->NewThread(driver.get(),true));
    driver.release();
}

std::unique_ptr<IAiAttacker> CreateAiAttacker(Unit& unit) {
    return std::make_unique<CAiAttackerImpl>(unit);
}

bool CAiAttackerImpl::IsBeingReclaimedOrCaptured(Entity* e) const {
    if (!e) return false;
    if (auto* q=mUnit->mCommandQueue) {
        const auto commands=q->mCommands;
        for (auto& ref:commands) {
            auto* cmd=ref.Get();
            if (!cmd || (cmd->mVariable.mType!=UNITCOMMAND_Reclaim &&
                         cmd->mVariable.mType!=UNITCOMMAND_Capture)) continue;
            if (cmd->mTarget.mEntity.Get()==e || cmd->mTarget.Resolve()==e) return true;
        }
    }
    auto* target=e->AsUnit();
    if (!target || !target->HasState(UNITSTATE_BeingCaptured)) return false;
    auto& engineers=mUnit->mSim->mRules->LookupCategory("ENGINEER");
    auto units=mUnit->mArmy->CollectUnits(engineers);
    for (auto* member:units.mMembers) {
        auto* unit=member ? member->AsUnit():nullptr;
        if (unit && !unit->IsDead() && !unit->IsDestroyed() && unit->mBuildTarget.Get()==e) return true;
    }
    return false;
}

bool CAiAttackerImpl::BeyondGuardRadius(const CAiTarget& t) const {
    if (!mUnit->HasState(UNITSTATE_Attacking)) return false;
    auto* guard=mUnit->GuardTarget();
    auto origin=guard ? guard->GetPosition():mUnit->mGuardState->position;
    // 0x15a0514 is the all-positive-zero vector. The comparison is bytewise.
    if (draw::CompareVectorBytes(origin,{})) {
        auto p=t.mType!=STITARGET_None && t.IsValid() ? t.Position(false):mUnit->GetPosition();
        if (Beyond(p,origin,mUnit->GetUnitBlueprint()->mAI.mGuardReturnRadius)) return true;
    }
    return UnseenBlip(*mUnit,t);
}

bool CAiAttackerImpl::BeyondEscortRadius(const CAiTarget& t) const {
    if (!mUnit->HasState(UNITSTATE_Attacking)) return false;
    auto* escort=mUnit->EscortTarget();
    auto origin=escort ? escort->GetPosition():mUnit->mGuardState->escortPosition;
    if (draw::CompareVectorBytes(origin,{}) &&
        Beyond(mUnit->GetPosition(),origin,mUnit->GetUnitBlueprint()->mAI.mEscortDefendRadius)) return true;
    return UnseenBlip(*mUnit,t);
}

void CAiAttackerImpl::UpdateDesiredTarget() {
    const auto& t=DesiredTarget();
    if ((t.mType!=STITARGET_None && !t.IsValid()) || t.LostOrDead()) {
        SetEvent(AIATTACKEVENT_Success);
        return;
    }
    auto* w=SelectWeapon(*mUnit,t);
    if (!w) {
        if (t.mType!=STITARGET_None && t.IsValid()) SetEvent(EAiAttackerEvent(3));
        return;
    }
    // Only three event names appear in the reflection data. Keep the
    // remaining numeric results distinct for command listeners.
    ScopedWeakPtr<CScriptObject> alive(this);
    auto decide=[&]() -> int {
        if (BeyondEscortRadius(t) || BeyondGuardRadius(t) || IsBeingReclaimedOrCaptured(t.Resolve()))
            return 5;
        const auto& bp=*mUnit->GetUnitBlueprint();
        if (bp.mAI.mAttacker.mRequireFiringTrajectory && bp.mAI.mAttacker.mRelocateToFire &&
            !w->mTrajectoryClear && mUnit->GetAttributes().mFireState!=FIRESTATE_HoldGround)
            return 6;
        float distanceSq=0;
        int range=w->RangeCheck(t,&distanceSq);
        if (!range) {
            if (!w->CanTarget(t)) return 3;
        } else if (!bp.mAir.mCanFly) {
            return range==1 ? 7:AIATTACKEVENT_OutOfRange;
        }
        if (bp.mAir.mHoverOverAttack && w->HoverRangeCheck(t)==3) return AIATTACKEVENT_OutOfRange;
        if (t.mType==STITARGET_Position && w->TriedGroundTarget() &&
            mUnit->mCommandQueue && mUnit->mCommandQueue->Second()) return 8;
        if (!w->CanTarget(t)) return 0;
        w->SetTarget(t);
        return AIATTACKEVENT_AcquiredDesiredTarget;
    };
    int result=decide();
    if (!alive.Get()) return;
    if (mRetryTicks>0 && --mRetryTicks==0) result=6;
    SetEvent(EAiAttackerEvent(result));
}
} // namespace Moho