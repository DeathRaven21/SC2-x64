#include "UnitMotion.h"
#include "SimPrecision.h"
#include "Camera.h"
#include "CUnitCommand.h"
#include "LuaVectorMath.h"
#include "PhysBody.h"
#include "RotationMath.h"
#include "Unit.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <cmath>

namespace Moho {
using Vec=gpg::Vector3;
using Quat=draw::Rotation;

// 0x7bbdd0 rounds acos to a float before doubling the angle. The x87
// CRT path at 0xf0e893 also rounds the radicand in the worker's mode.
Vec MotionRotationVector(Quat q) {
    float square=q.x*q.x+q.y*q.y+q.z*q.z;
    if (!(square>1.e-6f)) return {};
    if (SimPrecision::Single()) {
        const float half=q.w> -1.f ? (q.w<1.f
            ? float(draw::Atan2(std::sqrt((1.f+q.w)*(1.f-q.w)),q.w)) : 0.f) : draw::Pi;
        const float gain=1.f/std::sqrt(square);
        return Vec{q.x*gain,q.y*gain,q.z*gain}*(2.f*half);
    }
    float half=q.w> -1.f ? (q.w<1.f ? float(draw::Acos(q.w)):0.f):draw::Pi;
    double gain=1./draw::Sqrt(square);
    Vec axis{float(q.x*gain),float(q.y*gain),float(q.z*gain)};
    return axis*(2.f*half);
}

float CUnitMotion::AttackAltitude(Vec offset,const SCommandTarget& target) const {
    auto& physics=mUnit->GetUnitBlueprint()->mPhysics;
    auto position=mUnit->GetPosition();
    float floor=mUnit->mSim->mMap->HighestAt(position+offset);
    if (auto* e=target.Resolve(); e && e->mVariable.mLayer==LAYER_Air) {
        auto* other=target.mEntity.Get()->AsUnit();
        float height=other ? other->GetUnitBlueprint()->mPhysics.mElevation+floor:target.Position(false).y;
        float minimum=physics.mElevation*.5f+floor;
        return (minimum>height ? minimum:height)-position.y;
    }
    float elevation=mFlightMode==1 ? physics.mAttackElevation:physics.mElevation;
    float height=target.Position(false).y;
    return elevation+(height>floor?height:floor)-position.y;
}

namespace {
Vec TurnError(const SPhysBody& body,FlightSteering steering) {
    VAxes3 axes{};
    axes.row[0]=steering.motion;
    axes.row[1]=steering.up;
    axes.row[2]=steering.forward;
    draw::Orthonormalize(axes);
    auto a=draw::RotationFromAxes(axes);
    auto b=body.mRotation;
    // Inverse body rotation times desired rotation, in the scalar
    // multiply/add order used by 0x7b8e7f.
    b.x=-b.x;b.y=-b.y;b.z=-b.z;
    Quat q{a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
           a.z*b.y+b.x*a.w+a.x*b.w-a.y*b.z,
           a.x*b.z+b.y*a.w+a.y*b.w-a.z*b.x,
           a.y*b.x+b.z*a.w+a.z*b.w-a.x*b.y};
    return MotionRotationVector(q.w<0 ? draw::Negate(q):q);
}

bool SteerAsWing(const Unit& u) {
    return u.HasState(UNITSTATE_Guarding) && !u.HasState(UNITSTATE_Moving) &&
        !u.HasState(UNITSTATE_Ferrying) && !u.HasState(UNITSTATE_Attacking) &&
        !u.HasState(UNITSTATE_Building) && !u.HasState(UNITSTATE_Repairing);
}

bool CircleBuildTarget(const Unit& u) {
    return u.mBuildTarget.Get() && !u.HasCategory("PARALLELBUILDER") &&
        (u.HasState(UNITSTATE_Building) || u.HasState(UNITSTATE_Repairing) ||
         u.HasState(UNITSTATE_Reclaiming) || u.HasState(UNITSTATE_Capturing));
}

bool OnFinalApproach(const Unit& u) {
    auto* target=u.mBuildTarget.Get();
    if (!target) return false;
    auto diff=u.GetPosition()-target->mVariable.mTransform28.position;
    return draw::Sqrt(diff.z*diff.z+diff.x*diff.x)<40.;
}
} // namespace

FlightForces CUnitMotion::AirForces(const SPhysBody& body,Vec difference,Vec direction,
                                    Vec forward,Vec arrival,const SCommandTarget& target) {
    auto& u=*mUnit;
    auto& air=u.GetUnitBlueprint()->mAir;
    auto& attributes=u.GetAttributes().mValues;
    float scale=1.f/u.TransportLoad();
    float turn=attributes[4]*air.mKTurn*scale;
    float damping=attributes[5]*air.mKTurnDamping;
    float roll=air.mKRoll*scale;
    float lift=attributes[6]*air.mKLift*scale;
    FlightSteering steering{{1,0,0},{0,1,0},{0,0,1}};
    Vec velocity=difference;
    if ((air.mWinged && mCarrierApproach!=2) || SteerAsWing(u)) {
        SteerWinged(forward,difference,direction,arrival,steering,velocity,turn);
    } else if (!air.mHoverOverAttack && (CircleBuildTarget(u) || target.IsValid())) {
        CircleTarget(body,steering,velocity,target);
        turn*=air.mCirclingTurnMult;
    } else {
        BankAircraft(body,arrival,steering);
        mFlightTimer=0;
    }
    UpdateWobble();
    if (mHorizontal==HorizontalMotion::Stopped) steering.up=steering.up+mNormalOffsetD8;
    auto error=TurnError(body,steering);
    auto& q=body.mRotation;
    auto local=Quat{q.w,-q.x,-q.y,-q.z}.Rotate(body.mAngularMomentum);
    auto inertia=body.mInverseInertia;
    Vec spin{-(inertia.x*local.x),-(inertia.y*local.y),-(inertia.z*local.z)};
    auto v=body.mVelocity;
    float gain=FlightMoveGain(difference);
    Vec accel;
    if (mCarrierApproach==2 && OnFinalApproach(u)) {
        accel={(-v.x*2.f+velocity.x)*air.mKMove,
               (-v.y*1.25f+velocity.y)*lift,
               (-v.z*2.f+velocity.z)*air.mKMove};
    } else {
        accel={-v.x*gain+air.mKMove*velocity.x,
               -v.y*air.mKLiftDamping+velocity.y*lift,
               air.mKMove*velocity.z-v.z*gain};
    }
    mAngularMomentum={spin.x*damping+error.x*turn,spin.y*damping+error.y*turn,
                      air.mKRollDamping*spin.z+error.z*roll};
    auto gravity=u.mSim->mPhysConstants->mGravity;
    mAirForce=(accel-gravity)*body.mMass;
    mRequestedForce=(difference-gravity)*body.mMass;
    auto torque=q.Rotate({mAngularMomentum.x/inertia.x,mAngularMomentum.y/inertia.y,
                          mAngularMomentum.z/inertia.z});
    return {mAirForce,torque};
}
} // namespace Moho
