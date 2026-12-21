#include "UnitMotion.h"
#include "../gpg/FloatMath.h"
#include "DrawBounds.h"
#include "Orientation.h"
#include "RaisedPlatform.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitTerrain.h"
#include <algorithm>

namespace Moho {
gpg::Vector3 CUnitMotion::WaterNormal() {
    auto& physics=mUnit->GetUnitBlueprint()->mPhysics;
    mRoll.y=mRollVelocity.y=0;
    mRollVelocity=mRollVelocity*(1.f-physics.mRollDamping);
    mRoll=mRoll+mRollVelocity;
    mRollVelocity=mRollVelocity-mRoll*physics.mRollStability;

    gpg::Vector3 change{};
    bool up=mUnit->HasState(UNITSTATE_MovingUp);
    if (up || mUnit->HasState(UNITSTATE_MovingDown)) {
        auto axis=draw::RotationAxes(mUnit->GetTransform().rotation).row[2];
        axis.y=0;
        if (up) axis={-axis.x,-axis.y,-axis.z};
        change=axis*mDiveSpeed*4.f;
    }
    change=change*.25f;
    auto old=mDiveTilt*.75f;
    mDiveTilt={gpg::AddOrdered(change.x,old.x),gpg::AddOrdered(change.y,old.y),
               gpg::AddOrdered(change.z,old.z)};
    auto normal=mDiveTilt+gpg::Vector3{mRoll.x,1.f+mRoll.y,mRoll.z};
    draw::Normalize(normal);
    return normal;
}

void CUnitMotion::ConformToWater(VTransform& pose) {
    auto up=WaterNormal();
    const auto& map=*mUnit->mSim->mMap;
    auto& p=pose.position;
    float terrain=float(map.TerrainHeight(p.x,p.z));
    float raised=terrain+RaisedPlatformHeight(mRaisedPlatform.Get(),p);
    float water=map.WaterElevation();
    if (terrain>water && mUnit->mUnitVariable.mMovement==RULEUMT_Water) {
        mGroundHeight=p.y;
        return;
    }
    if (raised>terrain) water+=(raised-terrain);
    mGroundNormal={0,1,0};
    mGroundHeight=std::max(terrain+.25f,water+mSurfaceOffset);
    p.y=mGroundHeight;
    draw::AlignUp(pose.rotation,up);
}

void CUnitMotion::UpdateTravelLayer() {
    const auto& map=*mUnit->mSim->mMap;
    auto& physics=mUnit->GetUnitBlueprint()->mPhysics;
    auto layer=mUnit->mVariable.mLayer;
    auto movement=mUnit->mUnitVariable.mMovement;
    auto pose=mUnit->GetTransform();
    float land=float(map.TerrainHeight(pose.position.x,pose.position.z));
    float water=map.WaterElevation();
    if (movement==RULEUMT_AmphibiousFloating) water+=physics.mLayerChangeOffsetHeight;
    bool seabed=movement==RULEUMT_Land || movement==RULEUMT_Amphibious;
    bool floating=movement==RULEUMT_AmphibiousFloating ||
                  movement==RULEUMT_Hover || movement==RULEUMT_Jump;
    ELayer next;
    if (land>water && layer==LAYER_Seabed && seabed) next=LAYER_Land;
    else if (land>water && layer==LAYER_Water && floating) next=LAYER_Land;
    else if (land<water && layer==LAYER_Land && seabed) next=LAYER_Seabed;
    else if (land<water && layer==LAYER_Land && (floating || mUnit->HasState(UNITSTATE_Jumping)))
        next=LAYER_Water;
    else return;

    // The engine changes layers immediately. The optional interpolation
    // uses the current per-tick velocity to project the end transform.
    float duration=physics.mLayerTransitionDuration;
    if (layer!=LAYER_Seabed && next!=LAYER_Seabed && duration!=0) {
        mTransitionTick=1;
        mTransitionStart=VTransform::Load(pose);
        pose.position=pose.position+mVelocity*duration*10.f;
        if (next==LAYER_Land) ConformToTerrain(pose);
        else ConformToWater(pose);
        mTransitionEnd=VTransform::Load(pose);
    }
    ChangeUnitLayer(*mUnit,next);
}
} // namespace Moho
