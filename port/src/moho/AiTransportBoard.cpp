#include "AiTransportImpl.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "DrawBounds.h"
#include "EntityScript.h"
#include "Orientation.h"
#include "Unit.h"
#include "UnitAttachment.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
int CargoBone(Unit& cargo) {                                                   // 0x6a37a0
    auto* pose=cargo.CurrentPose();
    auto* skeleton=pose?pose->Skeleton():nullptr;
    auto* bp=cargo.GetUnitBlueprint();
    int bone=skeleton?skeleton->FindBone("AttachPoint"):-1;
    // 0x6a3815 branches past the second lookup when the supplied name is nonempty.
    if (skeleton && !*bp->mTransport.mAttachBone.c_str())
        bone=skeleton->FindBone(bp->mTransport.mAttachBone.c_str());
    return bone<0 && bp->mAir.mCanFly?0:bone;
}

SOCellPos Cell(Unit& cargo,gpg::Vector3 point) {
    auto* f=cargo.GetFootprint();
    return SOCellPos::FromCenter({point.x,point.z},f->mSizeX,f->mSizeZ);
}
} // namespace

const CAiTransportImpl::Attachment* CAiTransportImpl::Reservation(Unit* cargo) const {
    for (auto& a:mAttached) if (a.unit.Get()==cargo) return &a;
    return nullptr;
}

bool CAiTransportImpl::Reserve(Unit& cargo,int preferred) {
    auto& bp=*cargo.GetUnitBlueprint();
    if (!Compatible(bp)) return false;
    int child=CargoBone(cargo);
    auto points=AttachmentPoints(bp.mTransport.mAttachType);
    auto insert=[&](int index) {
        for (auto& a:mAttached) if (a.index==index) return false;
        Attachment entry{index,ScopedWeakPtr<Unit>(&cargo),child};
        InsertWeakRecords<0x0fffffff>(mAttached,0,1,entry);
        return true;
    };
    if (preferred>=0) return insert(preferred);
    for (auto& point:points) if (insert(point.index)) return true;
    return false;
}

void CAiTransportImpl::PruneReservations() {
    mAttached.erase(std::remove_if(mAttached.begin(),mAttached.end(),[this](auto& a) {
        auto* u=a.unit.Get();
        return !u || u->mUnit77C.Get()!=mUnit;
    }),mAttached.end());
}

void CAiTransportImpl::Board(Unit& unit,int parentBone,int childBone) {
    AttachUnit(unit,*mUnit,parentBone,childBone,{{1,0,0,0},{}});
    RemovePending(&unit,false);
    if (unit.mNavigator) unit.mNavigator->AbortMove(true);
    if (unit.mBuilder) unit.mBuilder->EnableRepairTasks(false);
    if (auto* pose=mUnit->CurrentPose())
        if (auto* source=pose->SourceBone(parentBone))
            CallEntityMethod(*mUnit,"OnTransportAttach",source->name.c_str(),unit.Table());
    Notify(AITRANSPORTEVENT_Load);
}

bool CAiTransportImpl::Attach(Unit& unit) {
    if (mTeleporter) {
        RemovePending(&unit,true);
        return true;
    }
    auto* slot=Reservation(&unit);
    if (!slot) return false;
    Board(unit,slot->index,slot->childBone);
    unit.mUnit77C.Set(mUnit);
    return true;
}

int CAiTransportImpl::CountPending() const {
    int n=0;
    for (auto* e:mPending.mMembers) if (e && !e->AsUnit()->IsDead()) ++n;
    return n;
}

void CAiTransportImpl::PlanLoading(const UnitSet& units,SCoordsVec2 point) {
    for (auto* e:units.mMembers) RemovePending(e?e->AsUnit():nullptr,false);
    auto p=mUnit->GetPosition();
    if (mMode==1 && units.mMembers.size()==1) {
        auto [w,x,y,z]=units.mMembers[0]->mVariable.mTransform28.rotation;
        mLoadHeading={(w*y+z*x)*2.f,(z*y-w*x)*2.f,1.f-(y*y+x*x)*2.f};
    } else {
        float x=point.x-p.x,z=point.z-p.z;
        double length=draw::Sqrt(z*z+x*x);
        mLoadHeading={};
        if (length>1e-6f) {
            float scale=1.f/float(length);
            mLoadHeading={x*scale,0,z*scale};
        }
    }
    mLoadPose.position={point.x,p.y,point.z};
    mLoadPose.rotation=draw::OrientFromDir(mLoadHeading);
    mLoadCenter=point;
    mPending=units;
    mPendingActive=false;
}

int CAiTransportImpl::ReservedBone(Unit* unit) const {
    auto* slot=Reservation(unit);
    return slot?slot->index:-1;
}

gpg::Vector3 CAiTransportImpl::BoardingPoint(Unit* unit) const {
    auto* slot=Reservation(unit);
    if (!slot) return {};
    auto offset=mUnit->LocalPose(slot->index).position;
    return mUnit->GetTransform().rotation.Rotate(offset)+mUnit->GetPosition();
}

VTransform CAiTransportImpl::BoardingPose(Unit* unit) const {
    auto* slot=Reservation(unit);
    return slot ? mUnit->WorldPose(slot->index):VTransform::Load(mUnit->GetTransform());
}

gpg::Vector3 CAiTransportImpl::BoardingDirection(Unit* unit) const {
    auto* slot=Reservation(unit);
    if (!slot) return {};
    auto forward=draw::RotationAxes(mUnit->LocalPose(slot->index).rotation).row[2];
    forward.y=0;
    return draw::Unit(mUnit->GetTransform().rotation.Rotate(forward));
}

SOCellPos CAiTransportImpl::BoardingCell(Unit& unit) const {
    return Reservation(&unit)?Cell(unit,BoardingPoint(&unit)):SOCellPos::Invalid();
}

SOCellPos CAiTransportImpl::LoadingCell(Unit& unit) const {
    auto* slot=Reservation(&unit);
    if (!slot) return SOCellPos::Invalid();
    auto point=mLoadPose.position;
    if (mMode!=1) {
        auto offset=mLoadPose.rotation.Rotate(mUnit->LocalPose(slot->index).position);
        point.x+=2.f*offset.x;
        point.z+=2.f*offset.z;
    }
    return Cell(unit,point);
}
} // namespace Moho
