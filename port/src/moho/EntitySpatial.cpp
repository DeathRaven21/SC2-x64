#include "Entity.h"
#include "EntitySpatial.h"
#include "EntityFrameVector.h"
#include "EntityIntel.h"
#include "PhysBody.h"
#include "TextureScroller.h"
#include "MatrixOps.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
EntitySpatialState::EntitySpatialState()=default;
EntitySpatialState::~EntitySpatialState()=default;

void Sim::QueueEntityPose(EntId id,const std::shared_ptr<CAniPose>& pose) {
    AppendFrameRecord(mEntityPoses,QueuedEntityPose{id,pose});                // 0x76bc90
}

namespace {
gpg::Vector3 SensorCenter(const Entity& e) {
    auto p=e.mVariable.mTransform28.position;
    p.y+=1.f;
    return p;
}
float SpatialExtent(float size,float offset,float skirt) {
    float width=std::fabs(offset)+skirt;
    return (size>width ? size : width)*0.5f;
}
} // namespace

void Entity::RefreshBounds() {
    if (mSpatial && mSpatial->collision) mSpatial->bounds=mSpatial->collision->Bounds();
}

void Entity::UpdateCollision() {
    if (!mSpatial || !mSpatial->collision) return;
    auto& shape=*mSpatial->collision;
    shape.SetPose(mVariable.mTransform28);
    if (auto* entry=mSpatial->entry.get()) {
        // The Unit override at 0x79ec60 only widens the spatial query.
        // Physical contacts and the bounds cache still use the true box.
        auto* unit=AsUnit();
        auto* box=unit ? shape.GetBox() : nullptr;
        auto* bp=box ? unit->GetUnitBlueprint() : nullptr;
        if (bp) {
            auto adjusted=draw::LoadBox(*box);
            const auto& p=bp->mPhysics;
            adjusted.extent.x=SpatialExtent(bp->mSizeX,p.mSkirtOffsetX,p.mSkirtSizeX);
            adjusted.extent.z=SpatialExtent(bp->mSizeZ,p.mSkirtOffsetZ,p.mSkirtSizeZ);
            entry->Update(draw::Enclose(adjusted));
        } else entry->Update(&shape);
    }
    RefreshBounds();
}

void Entity::ApplyPending() {
    auto& v=mVariable;
    v.mTransform44=VTransform::Load(v.mTransform28);
    v.mTransform28=VTransform::Load(mPendingCoords);
    v.mUnknown60=gpg::LoadX87(mPendingScale);
    if (mSpatial) {
        if (auto* h=mSpatial->history.get()) {
            h->poses[h->index]=v.mTransform44;
            h->index=(h->index+1)%25;
            h->poses[h->index]=v.mTransform28;
        }
        if (mSpatial->collision && !draw::Equal(v.mTransform28,v.mTransform44))
            UpdateCollision();
        if (mSpatial->intel && mSim) mSpatial->intel->Move(SensorCenter(*this),mSim->mTick);
    }
    if (mDirty.Empty() && mSim) mDirty.MoveToTailOf(&mSim->mDirty);
}

void Entity::PlaceIntel() {
    if (mSpatial && mSpatial->intel && mSim)
        mSpatial->intel->Place(SensorCenter(*this),mSim->mTick);
}

void Entity::SetPose(const VTransform& p) {
    SetPending(p,1.f);
    ApplyPending();
    ApplyPending(); // seed both previous and current before the next interpolation
    PlaceIntel();
}
} // namespace Moho
