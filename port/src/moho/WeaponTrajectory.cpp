#include "UnitWeapon.h"
#include "AimMath.h"
#include "BoundsTree.h"
#include "DrawBox.h"
#include "HeightMap.h"
#include "LuaVectorMath.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimPrecision.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
using Vec=gpg::Vector3;

void UnitWeapon::InitializeAim(Unit& unit,const RWeaponBlueprint& bp,
                               const RProjectileBlueprint* projectile,int slot) {
    mSim=unit.mSim;
    mUnit=&unit;
    mAttacker=unit.mAttacker;
    mBlueprint=&bp;
    mProjectile=projectile;
    mFiringRandomness=bp.mFiringRandomness;
    mIndex=slot;
    mAttributes=CWeaponAttributes(bp);
    mEnabled=!bp.mInitiallyDisabled;
    mAimReady=true;
    mHasFiringSolution=false;
    mTrajectoryClear=!bp.mValidateFiringTrajectory;
    mAimLabel="Default";
}

void UnitWeapon::SetAim(Vec v,float speed) {
    mAimDirection={gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
    mAimSpeed=speed;
}

Vec UnitWeapon::AimPosition() const {
    const auto p=mAimBone<0 ? mUnit->GetTransform().position : mUnit->WorldPose(mAimBone).position;
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}

int UnitWeapon::RangeCheck(const Vec& target,float* distanceSq) const {
    const auto& a=mAttributes;
    float d;
    if (distanceSq && *distanceSq>0) d=*distanceSq;
    else {
        auto p=mUnit->GetPosition();
        float x=target.x-(p.x+a.mOffset.x),z=target.z-(p.z+a.mOffset.z);
        d=x*x+z*z;
    }
    if (d>a.mMaxRadiusSq) return 3;
    if (d<=a.mMinRadiusSq) return 1;
    if (std::abs(target.y-mUnit->GetPosition().y)>a.mMaxHeightDiff) return 3;
    if (mBlueprint->mHeadingArcRange<180) {
        auto p=AimPosition();
        // 0x7df0fb compares the wrapped offset with the x87 product.
        // Its precision decides whether an exact 90-degree shot is in arc.
        auto outside=[&](auto radians) {
            using Real=decltype(radians);
            float heading=float(std::atan2(double(Real(target.x)-p.x),double(Real(target.z)-p.z)));
            auto facing=draw::AimHeading(mUnit->GetTransform().rotation);
            float offset=Real(heading-facing)-mBlueprint->mHeadingArcCenter*radians;
            return std::abs(draw::WrapAngle(offset))>mBlueprint->mHeadingArcRange*radians;
        };
        if (SimPrecision::Single() ? outside(draw::RadiansPerDegree)
                                   : outside(double(draw::RadiansPerDegree))) return 2;
    }
    if (distanceSq) *distanceSq=d;
    return 0;
}

bool UnitWeapon::UpdateTrajectory(bool force) {
    if ((draw::CompareVectorBytes(mUnit->GetPosition(),mUnit->mVariable.mTransform44.position) || force)
        && mTarget.IsValid())
        mTrajectoryClear=ValidateTrajectory(mTarget);
    return mTrajectoryClear;
}

bool UnitWeapon::ValidateTrajectory(const CAiTarget& target) {
    auto p=target.Position(true);
    if (auto* e=target.mEntity.Get()) p=e->GetVelocity()+p;
    return ValidateTrajectory(p);
}

bool UnitWeapon::ValidateTrajectory(const Entity& e) {
    auto velocity=e.GetVelocity();
    return ValidateTrajectory(velocity+e.WorldPose(-1).position);
}

// 0x708670 and 0x7e14f6 compare a stored horizontal distance, then
// scale the speed using the root retained at the caller's precision.
float AimSpeed(const RWeaponBlueprint& bp,Vec source,Vec target) {
    auto d=source-target;
    if (SimPrecision::Single()) {
        float distance=std::sqrt(d.x*d.x+d.z*d.z);
        if (bp.mMuzzleVelocityReduceDistance>distance)
            return std::sqrt(distance/bp.mMuzzleVelocityReduceDistance)*bp.mMuzzleVelocity;
        return bp.mMuzzleVelocity;
    }
    double distance=draw::Sqrt(d.x*d.x+d.z*d.z);
    if (bp.mMuzzleVelocityReduceDistance>float(distance))
        return float(std::sqrt(distance/bp.mMuzzleVelocityReduceDistance)*bp.mMuzzleVelocity);
    return bp.mMuzzleVelocity;
}

namespace {
draw::Ray TrajectoryRay(Vec a,Vec b) {
    auto [center,direction,extent]=draw::Segment3f::Between(a,b);
    return {center-direction*extent,direction,0,extent*2};
}

bool Reached(Vec delta,float time) {
    return draw::Sqrt(delta.DotReverse(delta))>=time;
}
} // namespace

bool UnitWeapon::ValidateTrajectory(Vec target) {
    // A blocked arc or a target inside minimum range can still have a
    // terrain-clear trajectory. Only a range/height failure exits here.
    if (RangeCheck(target)==3) return false;
    if (!mBlueprint->mValidateFiringTrajectory) return true;
    auto source=mUnit->GetVelocity()+AimPosition();
    if (mBlueprint->mBallisticArc==RULEUBA_None) {
        target.y+=.25f;
        SurfaceContact contact{};
        auto hit=mSim->mMap->TraceHeightField(TrajectoryRay(source,target),&contact);
        if (!HasCoordinates(hit) || !Reached(source-target,contact.time)) return true;
        mTrajectoryClear=false;
        return false;
    }

    float speed=AimSpeed(*mBlueprint,source,target);
    if (speed<=0 || !mHasFiringSolution) return false;
    float stepSpeed=speed*.1f;
    double angle=draw::Asin(mAimDirection.y);
    float up=float(draw::Sine(angle)*stepSpeed),horizontal=float(draw::Cosine(angle)*stepSpeed);
    float gravity=mSim->mPhysConstants->mGravity.y*(.1f*.1f*.5f);
    Vec direction{target.x-source.x,0,target.z-source.z};
    float time=float(draw::Sqrt(direction.z*direction.z+direction.x*direction.x)/horizontal);
    draw::Normalize(direction);
    float delta=time*.25f;
    Vec previous=source;
    for (float t=delta;t<=time;t+=delta) {
        auto next=direction*(t*horizontal)+source;
        next.y+=(t*gravity+up)*t;
        draw::Point2 times{};
        auto hit=mSim->mMap->Heights().Intersect(TrajectoryRay(previous,next),&times);
        if (HasCoordinates(hit) && Reached(previous-next,times.x)) return false;
        previous=next;
        if (!(t+delta>t)) break; // no progress for a zero or infinite flight time
    }
    return true;
}
} // namespace Moho
