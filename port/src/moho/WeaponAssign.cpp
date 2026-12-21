#include "UnitWeapon.h"
#include "AiAttacker.h"
#include "AiReconDB.h"
#include "EntityScript.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "WeaponBlueprint.h"
#include <cstdio>

namespace Moho {
const SCommandTarget* IAiAttacker::BodyTarget(UnitWeapon*& out) const {
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* w=WeaponAt(i);
        if (w && w->mTarget.IsValid() && w->mBlueprint && w->mBlueprint->mSlavedToBody) {
            out=w;
            return &w->mTarget;
        }
    }
    return nullptr;
}

UnitWeapon* IAiAttacker::SelectWeapon(const Unit& owner,const SCommandTarget& target) const {
    if (owner.IsBeingBuilt()) return nullptr;
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* weapon=WeaponAt(i);
        if (weapon && weapon->mEnabled && weapon->CanTarget(target)) return weapon;
    }
    return nullptr;
}

void UnitWeapon::PickNewTargetAimSpot() {
    if (mUnit && mSim) {
        const unsigned source=mUnit->GetId().value;
        const auto* entity=mTarget.mEntity.Get();
        const unsigned id=entity ? entity->mConstant.mEntity.value : ~0u;
        char text[11];
        if (entity) std::snprintf(text,sizeof text,"0x%08x",id);
        SIM_Log(*mSim,"UnitWeapon::PickNewTargetAimSpot() for 0x%08x, mTarget.mEntity=%s\n",
                source,entity ? text : "NULL");
        mSim->mSync.Update(&source,4);
        mSim->mSync.Update(&id,4);
    }
    if (mTarget.mType==STITARGET_None) return;
    if (mBlueprint->mAboveWaterTargetsOnly) mTarget.SelectTargetBone(TargetWaterSide::Above);
    else if (mBlueprint->mBelowWaterTargetsOnly) mTarget.SelectTargetBone(TargetWaterSide::Below);
    else mTarget.SelectTargetBone();
}

void UnitWeapon::SetTarget(const CAiTarget& target) {
    if (target==mTarget) return;
    const bool had=mTarget.mType!=STITARGET_None;
    const bool has=target.mType!=STITARGET_None;
    ScopedWeakPtr<CScriptObject> alive(this);
    if (had && !has) {
        CallEntityMethod(*this,"OnLostTarget");
        if (!alive.Get()) return;
        CallEntityMethod(*this,"OnHaltFire");
        if (!alive.Get()) return;
    } else if (has) UpdateBlacklist();

    mTarget=target;
    if (auto* attacker=mUnit ? mUnit->mAttacker : nullptr) {
        auto* selected=attacker->SelectWeapon(*mUnit,target);
        if (!selected) selected=attacker->PrimaryWeapon();
        if (selected==this) {
            Entity* e=mTarget.mEntity.Get();
            Entity* observed=e ? e->AsBlip() : nullptr;
            if (!observed && e && e->AsUnit()) {
                auto* recon=mUnit->mArmy ? mUnit->mArmy->GetRecon() : nullptr;
                if (recon) observed=recon->FindBlip(e->AsUnit());
            }
            mUnit->SetAttackTarget(observed);
        }
    }
    PickNewTargetAimSpot();
    if (!had && has) {
        OnGotTarget();
        if (!alive.Get()) return;
    }
    if (mTask && (!mBlueprint || !mBlueprint->mManualFire)) mTask->Wake(0,false);
    ResetMissCount();
    if (mBlueprint && mBlueprint->mValidateFiringTrajectory) UpdateTrajectory(false);
    mAimCounter=0;
}
} // namespace Moho
