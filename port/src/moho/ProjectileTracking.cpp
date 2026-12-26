#include "Projectile.h"
#include "SimPrecision.h"
#include "ProjectileCollision.h"
#include "BeamGeometry.h"
#include "FootPlantManipulator.h"
#include "PhysBody.h"
#include "EntityScript.h"
#include "GridLine.h"
#include "Orientation.h"
#include "STIMap.h"
#include "SharedRandom.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using draw::Rotation;

Vec Forward(Rotation q) {
    return {(q.w*q.y+q.z*q.x)*2.f,(q.z*q.y-q.w*q.x)*2.f,1.f-(q.y*q.y+q.x*q.x)*2.f};
}

Vec Lead(Vec position,Vec aim,Vec velocity,float speed) {
    const float inv=1.f/(speed*.1f);
    // Both estimates start at the current target position. The second uses
    // the travel time to the first estimate, in simulation ticks.
    auto travel=[&](Vec destination) {
        const float square=draw::DistanceSq(position,destination);
        return SimPrecision::Single() ? std::sqrt(square)*inv : float(draw::Sqrt(square)*inv);
    };
    return aim+velocity*travel(aim+velocity*travel(aim));
}

void ZigZag(Projectile& p,const STIMap& map,Vec position,Vec aim,Vec& direction) {
    const float extent=p.mAttributes.MaxZigZag();
    if (!(extent>0)) return;
    const float seconds=p.mAttributes.ZigZagFrequency();
    if (!(seconds>0)) return;
    if (p.mNextZigZag<=p.mSim->mTick) {
        if (!p.mSim->mRandom) throw std::logic_error("projectile zigzag requires a simulation stream");
        auto& rng=p.mSim->mRandom->mTwister;
        auto random=[&] { return float(RandomRange(rng,-extent,extent)); };
        p.mZigZag={random(),random(),random()};
        p.mNextZigZag=int(unsigned(p.mSim->mTick)+unsigned(FloorToInt(seconds*10.f))); // 0x6ba670
    }
    const float distance=float(draw::Sqrt(draw::DistanceSq(aim,position)));
    float scale=std::min(distance/extent,1.f);
    const auto center=position+draw::Unit(direction)*p.mMaxSpeed;
    auto displaced=center+p.mZigZag*scale;
    double terrain=map.TerrainHeight(displaced.x,displaced.z)+.5;
    float ground=center.y<=terrain ? center.y : float(terrain);
    displaced.y=std::max(displaced.y,ground);
    if (!p.mStayUnderwater)
        displaced.y=std::max(displaced.y,std::min(center.y,map.WaterElevation()+.5f));
    direction=displaced-position;
}

void KeepUnderwater(Rotation& rotation,float depth) {
    auto axis=Forward(rotation);
    if (!(axis.y>0)) return;
    const float t=depth/axis.y;
    if (!(t<1.f)) return;
    axis.y*=t;
    if (axis.z*axis.z+axis.y*axis.y+axis.x*axis.x<1e-6f) {
        const auto [w,x,y,z]=rotation;
        axis={(y*x-z*w)*2.f,1.f-(z*z+x*x)*2.f,(y*z+w*x)*2.f};
    } else draw::Normalize(axis);
    rotation=Rotation::Load(draw::OrientFromDir(axis));
}
} // namespace

void Projectile::TurnTowards(Rotation& q,Vec direction,float radians) {
    auto step=Rotation::Between(Forward(q),direction,{0,1,0});
    draw::LimitAngle(step,radians);
    // This inline product has its own operation order in the original.
    q={q.w*step.w-q.x*step.x-q.y*step.y-q.z*step.z,
       q.z*step.y+q.x*step.w+q.w*step.x-q.y*step.z,
       q.w*step.y+q.x*step.z+q.y*step.w-q.z*step.x,
       q.w*step.z+q.z*step.w+q.y*step.x-q.x*step.y};
}

Vec Projectile::ProjectVelocity(Vec axis,Vec v) {
    const float sq=axis.x*axis.x+axis.y*axis.y+axis.z*axis.z;
    if (!(sq>0)) return {};
    return axis*((v.y*axis.y+v.z*axis.z+v.x*axis.x)/sq);
}

Vec Projectile::RedirectRotation(Vec axis,Vec spin) {
    const float sq=axis.x*axis.x+axis.y*axis.y+axis.z*axis.z;
    if (!(sq>0)) return spin;
    if (SimPrecision::Single())
        return axis*std::sqrt((spin.x*spin.x+spin.y*spin.y+spin.z*spin.z)/sq);
    const double factor=std::sqrt((double(spin.x)*spin.x+double(spin.y)*spin.y+
                                   double(spin.z)*spin.z)/sq);
    return {float(axis.x*factor),float(axis.y*factor),float(axis.z*factor)};
}

void Projectile::Track(VTransform& pose) {
    if (mTarget.IsValid()) mTargetPosition=mTarget.Position(false);
    else {
        if (mTrackTarget) {
            CallEntityMethod(*this,"OnLostTarget");
            mTrackTarget=false;
        }
        if (!mGroundTarget) return;
    }
    if (!mSim || !mSim->mMap) throw std::logic_error("projectile tracking requires a simulation map");
    const auto& map=*mSim->mMap;
    auto aim=mTargetPosition;
    if (mLeadTarget && mMaxSpeed>0 && mTarget.IsValid())
        if (auto* e=mTarget.mEntity.Get()) aim=Lead(pose.position,aim,e->GetVelocity(),mMaxSpeed);
    if (mStayUnderwater) aim.y=std::min(aim.y,map.WaterElevation()-.25f);
    auto direction=aim-pose.position;
    if (mStayUnderwater && mUnderwater) {
        auto f=Forward(pose.rotation);
        if (f.x*direction.x+f.z*direction.z+f.y*direction.y<0) direction.y=0;
    }
    ZigZag(*this,map,pose.position,aim,direction);
    TurnTowards(pose.rotation,direction,mTurnRate*.0017453292f);
    if (mStayUnderwater && mUnderwater)
        KeepUnderwater(pose.rotation,map.WaterElevation()-pose.position.y);
    if (mVelocityAlign) mVelocity=ProjectVelocity(Forward(pose.rotation),mVelocity);
}

namespace {
void Spin(Projectile& p,draw::Rotation& rotation) {
    auto& spin=p.mRotationalVelocity;
    if (!(spin.x*spin.x+spin.y*spin.y+spin.z*spin.z>0)) return;
    if (p.mVelocityAlign || p.mTrackTarget) spin=Projectile::RedirectRotation({0,0,1},spin);
    else if (p.mStayUpright) spin=Projectile::RedirectRotation({0,1,0},spin);
    rotation=draw::Multiply(rotation,AngularStep(spin*.1f));
}
void Bounce(Projectile& p) {
    const auto normal=TerrainNormal(*p.mSim->mMap,p.mImpactPosition.x,p.mImpactPosition.z);
    const Vec damped=p.mVelocity*p.mBounceVelDamp;
    float k=(normal.z*damped.z+normal.y*damped.y+normal.x*damped.x)*2.f;
    p.mPendingVelocity=damped-normal*k;
    p.mImpactPosition=p.mImpactPosition+draw::Unit(p.mVelocity*(-1.f))*.05f;
    p.mImpactTime=-1.f;
    p.mHasPendingVelocity=true;
}
} // namespace

int Projectile::Update() {
    if (mImpactTime>=0) {
        Impact();
        return 1;
    }
    if (!mSim || !mSim->mMap) throw std::logic_error("projectile flight requires a simulation map");
    if (mHasPendingVelocity) {
        mVelocity=mPendingVelocity;
        mHasPendingVelocity=false;
    }

    auto pose=mVariable.mTransform28;
    const Vec initial=mVelocity;
    mVariable.mUnknown0C=mVariable.mUnknown0C+mScaleVelocity*.1f;
    mDirty.MoveToTailOf(&mSim->mDirty);

    const bool tracking=mTrackTarget;
    if (tracking) Track(pose);
    else mVelocity=mVelocity+mGravity*.1f;
    mVelocity=mVelocity+Forward(pose.rotation)*(mAcceleration*.1f);
    if (!tracking && mVelocityAlign)
        TurnTowards(pose.rotation,mVelocity,mTurnRate*.0017453292f);
    if (mMaxSpeed!=0) draw::LimitMagnitude(mVelocity,mMaxSpeed);
    if (mStayUpright) pose.rotation=draw::OrientFromDir(Forward(pose.rotation));
    pose.position=pose.position+(mVelocity+initial)*.05f;
    Spin(*this,pose.rotation);
    if (mStayUnderwater && mUnderwater)
        pose.position.y=std::min(pose.position.y,mSim->mMap->WaterElevation()-.01f);

    SetPending(pose,1);
    CheckProjectileCollision(*this);
    if (unsigned(mExpirationTick)<=unsigned(mSim->mTick) && mImpactTime<0) {
        mImpactTime=1;
        mImpactPosition=mPendingCoords.position;
        mImpactKind=mUnderwater ? IMPACT_Underwater:IMPACT_Air;
    }
    if (mImpactTime>=0) {
        float interval=mImpactTime;
        if (mImpactKind==IMPACT_Terrain) {
            const int before=mBounceCount;
            mBounceCount=int(unsigned(before)+1);
            if (before<mBounces) {
                Bounce(*this);
                interval*=.95f;
            }
        }
        // Bounce clears the impact time before the orientation sample,
        // while the pending scale uses the saved, shortened interval.
        pose.rotation=draw::Nlerp(mVariable.mTransform28.rotation,mPendingCoords.rotation,mImpactTime);
        pose.position=mImpactPosition;
        SetPending(pose,interval>.001f ? 1.f/interval:1000.f);
    }
    return 1;
}
} // namespace Moho