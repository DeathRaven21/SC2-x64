#include "AiAttackerImpl.h"
#include "BoundsTree.h"
#include "Unit.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
bool Stationary(const Entity& e) {
    return !draw::CompareVectorBytes(e.mVariable.mTransform28.position,e.mVariable.mTransform44.position);
}
template<class Event>
void AttachImpact(CAiAttackerImpl& attacker,UnitWeapon& weapon,ManyToOneBroadcaster<Event>* source) {
    if (!source) return;
    for (auto& task:attacker.mTargetTasks) {
        if (task && task->mWeapon==&weapon) {
            source->Set(task.get());
            return;
        }
    }
}
} // namespace

bool UnitWeapon::IsManual() const { return mBlueprint && mBlueprint->mManualFire; }
bool UnitWeapon::TriedGroundTarget() const { return int(mAimCounter)>=mBlueprint->mAttackGroundTries; }

void CAiAttackerImpl::Monitor(UnitWeapon& weapon,ManyToOneBroadcaster<EProjectileImpactEvent>* p) {
    AttachImpact(*this,weapon,p);
}
void CAiAttackerImpl::Monitor(UnitWeapon& weapon,ManyToOneBroadcaster<ECollisionBeamEvent>* p) {
    AttachImpact(*this,weapon,p);
}

void CAcquireTargetTask::OnEvent(EProjectileImpactEvent event) { Impact(int(event)); }
void CAcquireTargetTask::OnEvent(ECollisionBeamEvent event) { Impact(int(event)); }
void CAcquireTargetTask::Impact(int event) {
    if (!mWeapon->mBlueprint->mReTargetOnMiss) return;
    if (event==1) Miss();
    else if (event==0 || event==2) {
        mAttacker->SetRetryTicks(0);
        mWeapon->ResetMissCount();
    }
}

void CAcquireTargetTask::Miss() {
    const auto& desired=mAttacker->DesiredTarget();
    if (auto* e=desired.Resolve(); !mWeapon->mIndex && e && mUnit->HasUnitMotion() &&
        Stationary(*mUnit) && e->mVariable.mLayer!=LAYER_Air && Stationary(*e)) {
        mWeapon->IncrementMissCount();
        if (mWeapon->mMissCount>5) mAttacker->SetRetryTicks(30);                // 0x1528814
        else mWeapon->PickNewTargetAimSpot();
        return;
    }
    auto* e=mWeapon->mTarget.Resolve();
    if (!e || !Stationary(*mUnit) || e->mVariable.mLayer==LAYER_Air || !Stationary(*e)) return;
    mWeapon->IncrementMissCount();
    if (mWeapon->mMissCount<=10) {
        mWeapon->PickNewTargetAimSpot();
        return;
    }
    mWeapon->BlacklistTarget(e);
    // 0x697332 constructs an entity target with a null pointer. Its type
    // remains STITARGET_Entity, so this also ages the new blacklist entry.
    mWeapon->SetTarget(SCommandTarget(static_cast<Entity*>(nullptr)));
    if (mWeapon->IsManual() && mThread) mThread->StartWaiting();
}
} // namespace Moho
