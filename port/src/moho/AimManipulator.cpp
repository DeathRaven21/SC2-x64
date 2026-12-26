#include "AimManipulator.h"
#include "SimPrecision.h"
#include "AimMath.h"
#include "AniActor.h"
#include "BlueprintType.h"
#include "BoundsTree.h"
#include "EntityScript.h"
#include "LuaFactory.h"
#include "LuaVectorMath.h"
#include "ProjectileBlueprint.h"
#include "STIMap.h"
#include "Sim.h"
#include "TextureVertex.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace Moho {
using Vec=gpg::Vector3;

LuaMetatableFactory& AimMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Aim};
    return factory;
}

LuaObject CAimManipulator::Prototype(lua_State* state) {
    return state ? AimMethods().Get(state) : LuaObject{};
}

void CAimManipulator::RegisterTypes() {
    BUILDERARM_RegisterTypes();
    UnitWeapon::RegisterReflection();
    static BlueprintType<CAimManipulator> type("CAimManipulator",".?AVCAimManipulator@Moho@@",
        [](auto& t) { t.Defaults();t.template Base<IAniManipulator>(); });
}

gpg::RType* CAimManipulator::GetClass() const { return gpg::RTYPE_Of<CAimManipulator>(); }
gpg::RRef CAimManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CAimManipulator::CAimManipulator(UnitWeapon& w,Sim& sim,const char* label,int yaw,int pitch,int aim)
    : IAniManipulator(w.mUnit && w.mUnit->mActor ? *w.mUnit->mActor :
                       throw std::logic_error("aim controller needs an actor"),sim,0),
      mUnit(w.mUnit),mWeapon(&w),mLabel(label),mBlueprint(w.mBlueprint),mAimEnabled(true),
      mYawRange(draw::Pi),mYawStep(.062831849f),mPitchCenter(15),mPitchRange(30),mPitchStep(.061086524f) {
    Initialize(Prototype(sim.mLua));
    if (w.mProjectile) mPhysics=&w.mProjectile->mPhysics;
    AddBone(yaw);
    AddBone(pitch);
    mAimBone=aim>=0 ? aim : pitch>=0 ? pitch : yaw;
    if (auto* pose=w.mUnit->CurrentPose()) {
        if (auto* source=pose->SourceBone(yaw)) {
            double heading=draw::AimHeading(source->inverse.rotation);
            mYawCenter=SimPrecision::Single()
                ? float(heading+mBlueprint->mHeadingArcCenter*draw::RadiansPerDegree)
                : float(heading+double(mBlueprint->mHeadingArcCenter)*draw::RadiansPerDegree);
            mYawRange=mBlueprint->mHeadingArcRange*draw::RadiansPerDegree;
        }
    }
    w.mAimReady=false;
    mSet=false;
}

CAimManipulator::~CAimManipulator() {
    if (auto* weapon=mWeapon.Get()) weapon->mAimReady=true;
    mSet=false;
}

void CAimManipulator::SetHeadingOffset(float degrees) { mHeadingOffset=degrees*draw::RadiansPerDegree; }

void CAimManipulator::SetLimits(float a,float b,float yawStep,float c,float d,float pitchStep) {
    mYawCenter=draw::WrapAngle((double(a)+b)*.5);
    mYawStep=yawStep;
    mYawRange=float(std::abs(double(b)-a)*.5);
    mPitchCenter=draw::WrapAngle((double(c)+d)*.5);
    mPitchStep=pitchStep;
    mPitchRange=float(std::abs(double(d)-c)*.5);
}

void CAimManipulator::ApplyYaw(bool update) {
    if (auto* bone=mController->mPose->Bone(mBones[0].index)) {
        if (update) mYawRotation=draw::RotationY(mYaw);
        bone->Rotate(mYawRotation);
    }
}

void CAimManipulator::ApplyPitch(bool update) {
    if (auto* bone=mController->mPose->Bone(mBones[1].index)) {
        if (update) mPitchRotation=draw::RotationX(-mPitch);
        bone->Rotate(mPitchRotation);
    }
}

unsigned CAimManipulator::Turn(CAniPoseBone& bone,Vec direction,float center,float range,
                                float step,float tolerance,unsigned flags) {
    if (!(flags&4)) direction=draw::Unrotate(bone.World().rotation,direction);
    auto& current=flags&1 ? mYaw : mPitch;
    if (!(flags&1)) direction=draw::RotationX(center).Rotate(direction);
    VEulers3 angles{};
    draw::AimAngles(draw::OrientFromDir(direction).ToMatrix(),angles);
    float desired=flags&1 ? mHeadingOffset+angles.yaw : center-angles.pitch;
    float delta;
    if (range>=3.1405928f) delta=draw::WrapAngle(desired-current);
    else {
        float limited=draw::WrapAngle(desired-center);
        if (!(range>limited)) limited=range;
        if (-range>limited) limited=-range;
        delta=(limited+center)-current;
    }
    if (std::abs(delta)>step) delta=std::copysign(step,delta);
    current=draw::WrapAngle(SimPrecision::Single() ? current+delta : double(current)+delta);
    unsigned status=(flags&1) && std::abs(delta)>.001f ? 2:0;
    if ((flags&2) && mBlueprint && mBlueprint->mYawOnlyOnTarget) return status;
    double error=SimPrecision::Single() ? current-desired : double(current)-desired;
    return status | unsigned(std::abs(draw::WrapAngle(error))>tolerance);
}

bool CAimManipulator::Track(const Vec& direction,unsigned flags) {
    auto* weapon=mWeapon.Get();
    if (!weapon || !mController || !mController->mPose || mBones.size()<2) return false;
    float tolerance=weapon->mAttributes.mFiringTolerance*draw::RadiansPerDegree;
    auto& pose=*mController->mPose;
    unsigned status=0;
    if (auto* yaw=pose.Bone(mBones[0].index)) {
        status=Turn(*yaw,direction,mYawCenter,mYawRange,mYawStep,tolerance,flags|1);
        ApplyYaw(true);
    }
    if (auto* pitch=pose.Bone(mBones[1].index)) {
        status|=Turn(*pitch,direction,mPitchCenter,mPitchRange,mPitchStep,tolerance,flags|2);
        ApplyPitch(true);
    }
    bool moving=status&2;
    if (moving!=mTracking)
        CallEntityMethod(*weapon,moving ? "OnStartTracking":"OnStopTracking",mLabel.c_str());
    mTracking=moving;
    return !(status&1);
}

void CAimManipulator::Invalidate(UnitWeapon& w) {
    mReady=false;
    w.SetAim(InvalidVector3f(),0);
    w.mHasFiringSolution=false;
    ApplyYaw(true);
    ApplyPitch(true);
}

void CAimManipulator::Update() {
    auto* unit=mUnit.Get();
    if (!mAimEnabled || !unit || unit->IsBeingBuilt()) return;
    if (!mController || !mController->mPose || mBones.size()<2) return;
    auto* weapon=mWeapon.Get();
    if (mFrozen || !weapon || unit->IsDead() || unit->mUnitVariable.mUnknown04[2] ||
        unit->HasState(47) || unit->HasState(48)) {
        mReady=false;
        ApplyYaw(false);
        ApplyPitch(false);
        mSet=false;
        return;
    }

    auto& target=weapon->mTarget;
    if (target.mType==AITARGET_None) {
        if (mResetPoseTimer>0) {
            --mResetPoseTimer;
            ApplyYaw(true);
            ApplyPitch(true);
        } else Track({0,0,1},4);
        mReady=false;
    } else if (!target.IsValid()) {
        Invalidate(*weapon);
    } else {
        mResetPoseTimer=mResetPoseTime>0 ? mResetPoseTime :
            std::max(1,CeilToInt(weapon->mBlueprint->mTargetCheckInterval*10));
        auto previous=weapon->mAimDirection;
        // Unlike the x86 stack temporary, the native fallback speed
        // is deterministic if no valid previous aim bone is available.
        float speed=0;
        auto direction=AimDirection(target,speed);
        if (HasCoordinates(direction)) {
            mReady=Track(direction,0);
            // A Lua tracking callback can release the weapon.
            weapon=mWeapon.Get();
            if (weapon) {
                weapon->SetAim(direction,speed);
                weapon->mHasFiringSolution=true;
            }
        } else Invalidate(*weapon);
        if (mBlueprint->mValidateFiringTrajectory && draw::CompareVectorBytes(previous,direction))
            if (auto* live=mWeapon.Get()) live->UpdateTrajectory(mReady);
    }
    if (auto* live=mWeapon.Get(); live && !_stricmp(live->AimLabel().c_str(),mLabel.c_str()))
        live->mAimReady=mReady;
    Set(mReady);
}

namespace {
// 0x708a49. With alternate ballistics the horizontal projectile speed
// is recomputed from a gravity solution at each candidate impact point.
Vec GravityIntercept(const SPhysConstants& constants,const RWeaponBlueprint& bp,
                     const VTransform& muzzle,Vec point,Vec velocity,float& speed) {
    if (!(velocity.x*velocity.x+velocity.z*velocity.z+velocity.y*velocity.y>.001f)) return point;
    auto [w,x,y,z]=muzzle.rotation;
    float fx=(y*w+z*x)*2,fz=1-(y*y+x*x)*2;
    float projection=float(draw::Sqrt(fx*fx+fz*fz));
    float horizontal=speed*projection;
    if (!(horizontal>.001f)) return point;
    double initial=draw::DistanceXZ(muzzle.position,point);
    float time=SimPrecision::Single() ? float(initial)/horizontal : float(initial/horizontal);
    for (int i=0;i<10;++i) {
        auto next=velocity*time+point;
        float distance=float(draw::DistanceXZ(muzzle.position,next));
        speed=AimSpeed(bp,muzzle.position,next);
        float high=0,low=0;
        if (constants.BallisticAngles(muzzle.position,next,speed,&high,&low)) {
            auto v=draw::BallisticDirection(muzzle.position,next,bp.mBallisticArc==RULEUBA_HighArc ? high:low);
            double magnitude=draw::Sqrt(v.x*v.x+v.z*v.z);
            horizontal=SimPrecision::Single() ? float(magnitude)*speed : float(magnitude*speed);
        } else horizontal=speed*projection;
        float previous=time;
        time=distance/horizontal;
        if (!(std::abs(double(time)-previous)>.1f)) break;
    }
    return velocity*time+point;
}
} // namespace

Vec CAimManipulator::AimDirection(const CAiTarget& target,float& speed) const {
    auto* unit=mUnit.Get();
    auto* weapon=mWeapon.Get();
    if (!weapon || !unit) return InvalidVector3f();
    const auto& bp=*weapon->mBlueprint;
    auto* previous=mController ? mController->mPrevious.get() : nullptr;
    auto* bone=previous ? previous->Bone(mAimBone) : nullptr;
    if (!bone) {
        // The fallback returns the unit's forward vector without writing speed.
        auto [w,x,y,z]=unit->GetTransform().rotation;
        return {(w*y+z*x)*2,(z*y-w*x)*2,1-(y*y+x*x)*2};
    }
    auto muzzle=bone->World();
    if (unit->HasUnitMotion()) muzzle.position=unit->GetVelocity()+muzzle.position;
    auto* entity=target.mEntity.Get();
    auto velocity=entity ? entity->GetVelocity() : Vec{};
    auto point=target.Position(false)+velocity;
    speed=AimSpeed(bp,muzzle.position,point);
    if (bp.mLeadTarget && target.mType==AITARGET_Entity) {
        velocity=velocity*10;
        if (mPhysics && mPhysics->mTrackTarget) {
            point=draw::LeadTarget(nullptr,muzzle,mPhysics->mMaxSpeed,point,velocity);
        } else if (useAltBallistics && mPhysics && mPhysics->mUseGravity) {
            point=GravityIntercept(*mSim->mPhysConstants,bp,muzzle,point,velocity,speed);
        } else {
            float distance=float(draw::DistanceXZ(muzzle.position,point));
            Vec candidate{};
            for (int i=0;i<6;++i) {
                candidate=draw::LeadTarget(mPhysics,muzzle,speed,point,velocity);
                auto refine=[&](auto current) {
                    using Real=decltype(current);
                    Real updated=current*.3f+Real(draw::DistanceXZ(muzzle.position,candidate))*.7f;
                    speed=bp.mMuzzleVelocityReduceDistance>updated ?
                        float(std::sqrt(updated/bp.mMuzzleVelocityReduceDistance)*bp.mMuzzleVelocity) :
                        bp.mMuzzleVelocity;
                    distance=float(updated);
                    return std::abs(current-updated)>3;
                };
                if (!(SimPrecision::Single() ? refine(distance) : refine(double(distance)))) break;
            }
            point=candidate;
        }
    }
    if (!mPhysics || mPhysics->mTrackTarget || !mPhysics->mUseGravity)
        return draw::Unit(point-muzzle.position);
    float high=0,low=0;
    if (!mSim->mPhysConstants->BallisticAngles(muzzle.position,point,speed,&high,&low))
        return InvalidVector3f();
    return draw::BallisticDirection(muzzle.position,point,
        mBlueprint->mBallisticArc==RULEUBA_HighArc ? high:low);
}
} // namespace Moho
