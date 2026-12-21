#include "AiAttackerImpl.h"
#include "CommandQueue.h"
#include "EntityScript.h"
#include "ReconBlip.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
float HorizontalDistanceSq(gpg::Vector3 a,gpg::Vector3 b) {
    float x=a.x-b.x,z=a.z-b.z;
    return z*z+x*x;
}
bool VisibleTo(const Unit& unit,Entity* e) {
    auto* b=e ? e->AsBlip():nullptr;
    if (!b) return true;
    auto* source=b->mSource.Get();
    if (!source || !source->HasUnitMotion()) return true;
    unsigned i=unit.ArmyIndex();
    return i<b->mPerArmy.size() && (b->mPerArmy[i].mFlags&15)!=0;
}
} // namespace

float CAiAttackerImpl::TrackingRadius() const {
    if (mUnit->IsBeingBuilt()) return 0.f;
    float radius=0;
    for (auto& w:mWeapons) {
        if (!w || !w->mEnabled || w->IsManual()) continue;
        float r=w->mAttributes.mMaxRadius,tracking=w->mBlueprint->mTrackingRadius*r;
        if (radius<r) radius=r;
        if (radius<tracking) radius=tracking;
    }
    return radius;
}

bool CAiAttackerImpl::CanTarget(Entity* e) const {
    return CanTargetEntity(*mUnit,e);
}

bool IAiAttacker::CanTargetEntity(const Unit& owner,Entity* e) const {
    if (owner.IsBeingBuilt() || !VisibleTo(owner,e)) return false;
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* w=WeaponAt(i);
        if (w && w->CanTarget(e)) return true;
    }
    return false;
}

bool CAiAttackerImpl::CanTarget(const CAiTarget& t) const {
    return mUnit && IAiAttacker::CanTarget(*mUnit,t);
}

bool IAiAttacker::CanTarget(const Unit& owner,const SCommandTarget& t) const {
    if (owner.IsBeingBuilt() || !VisibleTo(owner,t.mEntity.Get())) return false;
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* w=WeaponAt(i);
        if (w && w->CanTarget(t)) return true;
    }
    return false;
}

bool IAiAttacker::InRange(const Unit& owner,const SCommandTarget& t) const {
    if (owner.IsBeingBuilt()) return false;
    for (unsigned i=0;i<WeaponCount();++i) {
        auto* w=WeaponAt(i);
        if (w && w->mEnabled && w->CanTarget(t) && w->RangeCheck(t)==0) return true;
    }
    return false;
}

bool CAiAttackerImpl::InRange(const CAiTarget& t) const {
    return mUnit && IAiAttacker::InRange(*mUnit,t);
}

bool CAiAttackerImpl::InRange(const UnitWeapon* w,const CAiTarget& t) const {
    return !mUnit->IsBeingBuilt() && w && w->mEnabled && w->CanTarget(t) && w->RangeCheck(t)==0;
}

// 0x694050 tests the interior of an enabled weapon's circle. The single
// weapon query also accepts the perimeter and ignores the enabled flag.
bool CAiAttackerImpl::InRadius(gpg::Vector3 p) const {
    if (mUnit->IsBeingBuilt()) return false;
    float d=HorizontalDistanceSq(mUnit->GetPosition(),p);
    for (auto& w:mWeapons)
        if (w && w->mEnabled && d<w->mAttributes.mMaxRadiusSq) return true;
    return false;
}
bool CAiAttackerImpl::InRadius(const UnitWeapon* w,gpg::Vector3 p) const {
    return !mUnit->IsBeingBuilt() && w &&
           !(HorizontalDistanceSq(mUnit->GetPosition(),p)>w->mAttributes.mMaxRadiusSq);
}

int UnitWeapon::HoverRangeCheck(const CAiTarget& t) const {
    float radius=mBlueprint->mHoverOverAttackRange;
    return HorizontalDistanceSq(t.Position(true),mUnit->GetPosition())>radius*radius ? 3:0;
}

bool CAiAttackerImpl::InHoverRange(const CAiTarget& t) const {
    auto* w=SelectWeapon(*mUnit,t);
    return w && w->HoverRangeCheck(t)!=3;
}

bool CAiAttackerImpl::TooClose(const CAiTarget& t) const {
    if (mUnit->IsBeingBuilt()) return false;
    bool close=false;
    for (auto& w:mWeapons) {
        if (!w || !w->CanTarget(t)) continue;
        int result=w->RangeCheck(t);
        if (result==0 && w->mEnabled) return false;
        if (result==1) close=true;
    }
    return close;
}

bool CAiAttackerImpl::TrajectoryClear(UnitWeapon& w,const CAiTarget& t) const {
    return w.mTarget.Resolve()==t.Resolve() ? w.mTrajectoryClear:w.ValidateTrajectory(t);
}

Entity* CAiAttackerImpl::ParentTarget(const UnitWeapon& w) const {
    auto* e=mUnit->mParent.Get();
    auto* unit=e ? e->AsUnit():nullptr;
    if (!unit || !unit->mAttacker) return nullptr;
    auto t=unit->mAttacker->DesiredTarget();
    return t.Resolve() && CanTarget(t) && w.RangeCheck(t)==0 ? t.Resolve():nullptr;
}

void CAiAttackerImpl::AssignFocus(Entity* target) {
    mUnit->mBuildTarget.Set(target);
    if (target) CallEntityMethod(*mUnit,"OnAssignedFocusEntity");
    mUnit->mUnknown9B2=true;
    Notify(EAiAttackerEvent(9));
}

bool CAcquireTargetTask::CanInitiateAttack() const {
    if (!mWeapon->mBlueprint->mAutoInitiateAttackCommand || !mUnit->mCommandQueue) return false;
    auto* command=mUnit->mCommandQueue->Front();
    if (!command) return true;
    if (mUnit->mCommandQueue->At(1) || (command->mVariable.mType!=UNITCOMMAND_Attack &&
                                      command->mVariable.mType!=UNITCOMMAND_FormAttack)) return false;
    auto t=command->mTarget;
    auto* e=command->mTarget.mEntity.Get();
    return t.mType==STITARGET_Entity && (!e || e->mVariable.mUnknown115 || e->mUnknown1A1);
}
} // namespace Moho