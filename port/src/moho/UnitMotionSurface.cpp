#include "UnitMotion.h"
#include "SimPrecision.h"
#include "../gpg/FloatMath.h"
#include "BoundsTree.h"
#include "DrawMath.h"
#include "Orientation.h"
#include "SharedRandom.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitTerrain.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

float LengthSquared(Vec v) { return v.x*v.x+v.y*v.y+v.z*v.z; }

CMersenneTwister& SimulationRandom(const Unit& u) {
    if (!u.mSim->mRandom) throw std::logic_error("unit motion requires a simulation random stream");
    return u.mSim->mRandom->mTwister;
}
} // namespace

bool CUnitMotion::AdvanceDive() {
    float target=mUnit->GetAttributes().mValues[1];
    if (target==0) return false;
    if (!mUnit->HasState(UNITSTATE_MovingUp) && !mUnit->HasState(UNITSTATE_MovingDown)) {
        mDiveSpeed=0;
        return false;
    }
    auto& map=*mUnit->mSim->mMap;
    auto& p=mUnit->GetPosition();
    float floor=float(map.TerrainHeight(p.x,p.z))+.25f-map.WaterElevation();
    if (floor>0) floor=0;
    if (floor>target) target=floor;
    float phase=std::fabs(mSurfaceOffset/target);
    float speed=mUnit->GetUnitBlueprint()->mPhysics.mDiveSurfaceSpeed*.1f;
    if (phase>.5f) phase=1.f-phase;
    long double angle=SimPrecision::Single() ? phase*3.1415927f : static_cast<long double>(phase)*3.1415927f;
    float step=float(draw::Sine(angle)*speed);
    mDiveSpeed=speed*.1f>step ? speed*.1f:step;
    if (mUnit->HasState(UNITSTATE_MovingUp)) {
        mSurfaceOffset=gpg::AddOrdered(mSurfaceOffset,mDiveSpeed);
        if (mSurfaceOffset>0) mSurfaceOffset=0;
        if (mSurfaceOffset==0) {
            ChangeUnitLayer(*mUnit,mTargetLayer);
            mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_MovingUp);
            SetVerticalMotion(VerticalMotion::Top);
        }
    } else if (mUnit->HasState(UNITSTATE_MovingDown)) {
        float next=mSurfaceOffset-mDiveSpeed;
        mSurfaceOffset=next>target ? next:target;
        if (target>=mSurfaceOffset) {
            ChangeUnitLayer(*mUnit,mTargetLayer);
            mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_MovingDown);
            SetVerticalMotion(VerticalMotion::Bottom);
        }
    }
    return true;
}

void CUnitMotion::StartTumbling() {
    SetMotionState(MotionState::Ballistic);
    auto& body=mUnit->RequireBody();
    auto& rng=SimulationRandom(*mUnit);
    // Each original limit is first capped at .05, then raised to a
    // larger minimum. These three minima therefore always win.
    bool stopped=draw::CompareVectorBytes(mVelocity,{})==0;
    float x=float(RandomRange(rng,stopped ? -.15f:0.f,.15f));
    float y=float(RandomRange(rng,-.2f,.2f));
    float z=float(RandomRange(rng,-.25f,.25f));
    if (stopped) mVelocity={0,0,x*2};
    auto inertia=body.mInverseInertia;
    mAngularMomentum=body.mRotation.Rotate({x/inertia.x,y/inertia.y,z/inertia.z});
}

void CUnitMotion::AdvanceWater(VTransform& pose) {
    bool moving=!mUnit->IsDead() && ApplyNavigation(pose);
    bool diving=AdvanceDive();
    if (!moving && mUnit->IsDead()) StartTumbling();
    if (moving || diving || LengthSquared(mDiveTilt)>1e-6f) ConformToWater(pose);
    SetMoving(moving);
}

void CUnitMotion::UpdateBank(Vec velocity) {
    auto& physics=mUnit->GetUnitBlueprint()->mPhysics;
    float scale=physics.mBankingSlope/physics.mMaxAcceleration;
    Vec banking{velocity.x*10.f,0,velocity.z*10.f};
    mRoll=mRoll*.8f+banking*scale*.2f;
    UpdateWobble();
}

void CUnitMotion::UpdateWobble() {
    auto& physics=mUnit->GetUnitBlueprint()->mPhysics;
    if (unsigned(mUnit->mSim->mTick)%5==0) {
        auto& rng=SimulationRandom(*mUnit);
        float range=physics.mWobbleFactor;
        mWobbleTarget.x=float(RandomRange(rng,-range,range));
        mWobbleTarget.z=float(RandomRange(rng,-range,range));
    }
    auto delta=mWobbleTarget-mNormalOffsetD8;
    draw::LimitMagnitude(delta,physics.mWobbleSpeed*.1f);
    mWobbleVelocity=delta+mWobbleVelocity;
    draw::LimitMagnitude(mWobbleVelocity,physics.mWobbleSpeed);
    mNormalOffsetD8=mWobbleVelocity+mNormalOffsetD8*.98f;
}

void CUnitMotion::AdvanceHover(VTransform& pose) {
    bool moving=!mUnit->IsDead() && ApplyNavigation(pose);
    UpdateBank(mPreviousVelocity);
    if (mUnit->IsDead()) {
        mUnit->RequireBody().SetTransform(pose);
        ChangeUnitLayer(*mUnit,LAYER_Air);
        StartTumbling();
    }
    ConformToTerrain(pose);
    SetMoving(moving);
}

void CUnitMotion::AdvanceJumpAltitude(VTransform& pose) {
    if (mJumpHeight==0) return;
    float speed=mVerticalSpeed*.1f;
    if (mUnit->HasState(UNITSTATE_MovingUp)) {
        float progress=std::fabs(mVerticalOffset/mJumpHeight);
        // 0x7be976 multiplies the phase before FSIN. The worker rounds
        // that angle and the sine product to 24 bits before adding speed.
        float lift;
        if (SimPrecision::Single()) {
            float angle=progress*3.1415927f;
            float extra=float(draw::Sine(angle)*speed);
            lift=speed+extra;
        } else {
            lift=float(speed+speed*draw::Sine(static_cast<long double>(progress)*3.1415927f));
        }
        float next=mVerticalOffset+lift;
        mVerticalOffset=next<mJumpHeight ? next:mJumpHeight;
        // The frame reaching the top switches layer without another Y step.
        if (mVerticalOffset>=mJumpHeight) {
            ChangeUnitLayer(*mUnit,mTargetLayer);
            mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_MovingUp);
            SetVerticalMotion(VerticalMotion::Top);
        } else pose.position.y+=lift;
    } else if (mUnit->HasState(UNITSTATE_MovingDown)) {
        float next=mVerticalOffset-speed;
        mVerticalOffset=next>0 ? next:0;
        if (mVerticalOffset==0) {
            ChangeUnitLayer(*mUnit,mTargetLayer);
            mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_MovingDown);
            SetVerticalMotion(VerticalMotion::Bottom);
            mJumpHeight=mVerticalSpeed=0;
        }
        pose.position.y-=speed;
    } else {
        auto& p=mUnit->GetPosition();
        mGroundHeight=float(mUnit->mSim->mMap->TerrainHeight(p.x,p.z));
        float delta=pose.position.y-(mVerticalOffset+mGroundHeight);
        if (!(delta<0)) delta=0;
        if (delta<-speed) delta=-speed;
        pose.position.y-=delta;
    }
}

void CUnitMotion::AdvanceJump(VTransform& pose) {
    bool moving=!mUnit->IsDead() && ApplyNavigation(pose);
    AdvanceJumpAltitude(pose);
    UpdateBank(mVelocity);
    draw::AlignUp(pose.rotation,mNormalOffsetD8+(mRoll+mGroundNormal));
    if (mUnit->IsDead()) {
        mUnit->RequireBody().SetTransform(pose);
        ChangeUnitLayer(*mUnit,LAYER_Air);
        StartTumbling();
    }
    SetMoving(moving);
}
} // namespace Moho
