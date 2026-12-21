#include "AiTransportImpl.h"
#include "AiBuilder.h"
#include "EntityScript.h"
#include "Unit.h"
#include "UnitAttachment.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
int Slots(Unit& u) { return u.GetUnitBlueprint()->mTransport.mStorageSize; }
void EnableRepairs(Unit& u,bool flag) {
    if (u.mBuilder) u.mBuilder->EnableRepairTasks(flag);
}
void Leave(Unit& unit,Unit& carrier,bool grounded) {
    CallEntityMethod(unit,"OnRemoveFromStorage",&carrier);
    unit.mUnit77C.Set(nullptr);
    DetachUnit(unit,carrier,grounded);
}
} // namespace

bool CAiTransportImpl::CanStore(const RUnitBlueprint& blueprint) const {
    const auto& cargo=blueprint.mTransport;
    if (mTeleporter && cargo.mTeleportTime>=0) return true;
    return cargo.mStorageSize>=0 &&
           int(unsigned(mReserved)+unsigned(mUsed)+unsigned(cargo.mStorageSize))<=mSlots;
}

int CAiTransportImpl::ReservePickup(Unit& cargo,gpg::Vector3& position,gpg::Vector3& direction,
                                   float& height) {
    if (mLanding.empty()) throw std::logic_error("transport pickup requires a landing bone");
    mPickup.Insert(&cargo);
    auto pose=mUnit->WorldPose(mLanding.at(mLandingIndex).index);
    position=pose.position;
    auto [w,x,y,z]=pose.rotation;
    direction={-(w*y+z*x)*2.f,-(z*y-w*x)*2.f,-(1.f-(y*y+x*x)*2.f)};
    height=position.y-mUnit->GetPosition().y;
    int delay=mPickupDelay;
    mLandingIndex=(mLandingIndex+1)%mLanding.size();
    if (!mLandingIndex) mPickupDelay=(mPickupDelay+5)%50;
    // The original counts the request even on repeated insertion.
    mReserved=int(unsigned(mReserved)+unsigned(Slots(cargo)));
    return delay;
}

void CAiTransportImpl::CancelPickup(Unit& cargo) {
    if (mPickup.Erase(&cargo)) mReserved=int(unsigned(mReserved)-unsigned(Slots(cargo)));
}

void CAiTransportImpl::AddToStorage(Unit& unit) {
    CallEntityMethod(unit,"OnAddToStorage",mUnit);
    CancelPickup(unit);
    RemovePending(&unit,false);
    AttachUnit(unit,*mUnit,-1,-1,{{1,0,0,0},{}});
    unit.mUnit77C.Set(mUnit);
    mStored.Insert(&unit);
    mUsed=int(unsigned(mUsed)+unsigned(Slots(unit)));
    EnableRepairs(unit,false);
}

void CAiTransportImpl::RemoveFromStorage(Unit& unit) {
    Leave(unit,*mUnit,true);
    mStored.Erase(&unit);
    mUsed=int(unsigned(mUsed)-unsigned(Slots(unit)));
    EnableRepairs(unit,true);
}

VTransform CAiTransportImpl::LaunchFromStorage(Unit& unit) {
    Leave(unit,*mUnit,false);
    mStored.Erase(&unit);
    const auto& points=mLaunching.empty()?mLanding:mLaunching;
    if (points.empty()) throw std::logic_error("transport launch requires an attachment point");
    mLaunchIndex=(mLaunchIndex+1)%points.size();
    auto pose=VTransform::Load(mUnit->WorldPose(points[mLaunchIndex].index));
    mUsed=int(unsigned(mUsed)-unsigned(Slots(unit)));
    EnableRepairs(unit,true);
    return pose;
}

UnitSet CAiTransportImpl::EmptyStorage() {
    UnitSet result;
    auto stored=Stored();
    for (auto* e:stored.mMembers) {
        auto& unit=*e->AsUnit();
        CallEntityMethod(unit,"OnRemoveFromStorage",mUnit);
        // Bulk release only clears the transport pointer via a successful
        // detach. Individual releases clear it even for stale attachments.
        DetachUnit(unit,*mUnit,true);
        mUsed=int(unsigned(mUsed)-unsigned(Slots(unit)));
        result.Insert(&unit);
        EnableRepairs(unit,true);
    }
    mStored.mMembers.ResetStorage();
    return result;
}

gpg::Vector3 CAiTransportImpl::BeaconPosition() {
    if (auto* u=mLinkedUnit.Get();u && !u->IsDead() && !u->IsDestroyed()) {
        auto p=u->GetPosition();
        return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    }
    mUnit->mVariable.mUnknown18&=~4;
    return {};
}

bool CAiTransportImpl::BeaconIdle() const {
    auto* u=mLinkedUnit.Get();
    return u && !u->IsDead() && !u->IsDestroyed() && u->IsIdle();
}
} // namespace Moho
