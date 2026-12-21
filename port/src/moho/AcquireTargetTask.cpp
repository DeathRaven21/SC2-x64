#include "AiAttackerImpl.h"
#include "BoundsTree.h"
#include "IssueCommand.h"
#include "Projectile.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"

namespace Moho {
// 0x6968d0. The acquisition thread returns one tick more than the cache
// interval except when a pending command already controls this weapon.
int CAcquireTargetTask::Execute() {
    auto& w=*mWeapon;
    auto& a=*mAttacker;
    auto& unit=*mUnit;
    const auto& bp=*w.mBlueprint;
    int interval=Interval(),delay=interval+1;
    bool unpack=unit.GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack;
    if (unpack && (unit.HasState(UNITSTATE_Moving) ||
                   unit.HasState(UNITSTATE_TransportLoading) ||
                   unit.HasState(UNITSTATE_WaitingForTransport))) return delay;
    if (draw::CompareVectorBytes(unit.GetPosition(),unit.mVariable.mTransform44.position))
        w.ClearBlacklist();
    if (!w.mEnabled) return delay;

    auto clear=[&]() -> int {
        ScopedWeakPtr<CScriptObject> alive(&w);
        w.SetTarget({});
        return alive.Get() && w.IsManual() ? kTaskWait:delay;
    };
    auto* primary=a.PrimaryWeapon();
    if (primary && primary!=&w) {
        auto& t=primary->mTarget;
        if (bp.mStopOnPrimaryWeaponBusy && t.IsValid() && primary->CanTarget(t)) return clear();
        if (bp.mPrefersPrimaryWeaponTarget && t.IsValid() && w.CanTarget(t) &&
            !w.RangeCheck(t.Position(false))) {
            w.SetTarget(t);
            return delay;
        }
    }
    auto& desired=a.DesiredTarget();
    if (a.SelectWeapon(unit,desired)==&w && a.mEvent==AIATTACKEVENT_AcquiredDesiredTarget)
        return 1;
    auto& current=w.mTarget;
    if (unit.HasState(UNITSTATE_Attacking) && current.mType!=STITARGET_None &&
        ((bp.mAutoInitiateAttackCommand && !CanInitiateAttack()) || unpack)) return 1;
    if (!bp.mAlwaysRecheckTarget && !w.RangeCheck(current) && w.CanTarget(current) &&
        current.IsValid() && !a.IsBeingReclaimedOrCaptured(current.Resolve())) return delay;
    if (unit.GetAttributes().mFireState==FIRESTATE_HoldFire) return clear();
    if (bp.mTargetType==RULEWTT_Projectile) {
        if (auto* p=a.ChooseProjectile(w)) w.SetTarget(CAiTarget(p));
        else if (!current.IsValid() && !desired.IsValid()) w.SetTarget({});
        return delay;
    }
    if (!(current==desired) && desired.IsValid() && !w.RangeCheck(desired) &&
        w.CanTarget(desired) && !bp.mRequiresUniqueTarget && !bp.mPrefersNonPrimaryWeaponTarget) {
        w.SetTarget(desired);
        return delay;
    }
    if (current==desired && current.IsValid() && !w.RangeCheck(current) && w.CanTarget(current))
        return delay;

    float radius=w.mAttributes.mMaxRadius;
    float tracking=bp.mTrackingRadius*radius;
    if (radius<tracking) radius=tracking;
    bool directional=!bp.mChooseClosest && (bp.mTurreted || bp.mSlavedToBody);
    if (auto* e=a.ParentTarget(w)) {
        w.SetTarget(CAiTarget(e));
        return delay;
    }
    const auto& list=unit.mGuardState->Candidates(unit,unsigned(interval));
    if (auto* e=a.ChooseTarget(w,list,radius,directional)) {
        bool attack=CanInitiateAttack();
        ScopedWeakPtr<Entity> owner(&unit),target(e);
        w.SetTarget(CAiTarget(e));
        if (attack && owner.Get() && target.Get()) {
            CommandUnits one;
            one.Insert(&unit);
            SUnitCommand order(UNITCOMMAND_Attack);
            order.mTarget={STITARGET_Entity,e->mConstant.mEntity,{}};
            UNIT_IssueCommand(*unit.mSim,order,one,true,UNIT_CanIssueCommand);
        }
        return delay;
    }
    if (desired.IsValid() && w.CanTarget(desired)) {
        w.SetTarget(desired);
        return delay;
    }
    return clear();
}
} // namespace Moho
