#include "UnitWeapon.h"
#include "AiAttacker.h"
#include "BoundsTree.h"
#include "DrawMath.h"
#include "GridLine.h"
#include "Orientation.h"
#include "LuaVectorMath.h"
#include "Projectile.h"
#include "ProjectileBlueprint.h"
#include "RandomStream.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include <stdexcept>
#include <utility>

namespace Moho {
namespace {
// 0x7dfa38. Preserve the original addition order in each component.
Quaternionf Scatter(Quaternionf p,Quaternionf q) {
    return {
        p.w*q.w-p.x*q.x-p.y*q.y-p.z*q.z,
        p.y*q.z+p.x*q.w+p.w*q.x-p.z*q.y,
        p.z*q.x+p.y*q.w+p.w*q.y-p.x*q.z,
        p.x*q.y+p.z*q.w+p.w*q.z-p.y*q.x
    };
}
} // namespace

Projectile* UnitWeapon::CreateProjectileAtBone(int bone) {
    if (!mProjectile) return nullptr;
    if (!mUnit || !mBlueprint || !mSim || !mSim->mSpawn || !mSim->mRandom)
        throw std::logic_error("weapon requires an active simulation and spawn service");
    const bool scatter=mFiringRandomness>0;
    auto pose=mUnit->WorldPose(bone);
    if (mProjectile->mPhysics.mStraightDownOrdinance) {
        pose.rotation=draw::OrientFromDir({0,-1,0});
    } else if (mBlueprint->mUseFiringSolutionInsteadOfAimBone &&
               draw::CompareVectorBytes(mAimDirection,InvalidVector3f())) {
        pose.rotation=draw::OrientFromDir(draw::Unit(mAimDirection));
    }
    if (scatter) {
        auto& rng=*mSim->mRandom;
        const float scale=mFiringRandomness;
        const float pitch=float(rng.Gaussian())*scale*draw::RadiansPerDegree;
        const float yaw=float(rng.Gaussian())*scale*draw::RadiansPerDegree;
        pose.rotation=Scatter(pose.rotation,draw::Orientation(yaw,pitch));
    }
    ProjectileLaunch data{*mSim,mUnit->mArmy,*mUnit,pose,
                          mAttributes.mDamage,mAttributes.mDamageRadius,mAttributes.DamageType(),
                          mTarget,mBlueprint->mCollideFriendly,mBlueprint->mSalvoSize};
    // The active Entity constructor uses a mutable reference to the shared
    // blueprint. Projectile creation borrows that record unchanged.
    auto launch=CreateProjectile(const_cast<RProjectileBlueprint*>(mProjectile),data);
    Projectile* p=launch.get();
    mSim->mSpawn->Adopt(std::move(launch));
    auto delta=pose.position-mTarget.Position(false);
    if (mBlueprint->mMuzzleVelocity!=0) {
        float speed=mAimSpeed;
        if (!mHasFiringSolution) {
            const float distance=float(draw::Sqrt(delta.z*delta.z+delta.y*delta.y+delta.x*delta.x));
            speed=float(mBlueprint->MuzzleVelocity(distance,mSim->mRandom));
        }
        draw::Normalize(p->mVelocity);
        p->mVelocity=p->mVelocity*speed;
    }
    auto expires=[&](float seconds) {
        p->mExpirationTick=int(unsigned(p->mSim->mTick)+unsigned(RoundToInt(seconds*10.f)));
    };
    if (mBlueprint->mProjectileLifetime>0) expires(mBlueprint->mProjectileLifetime);
    if (mBlueprint->mProjectileLifetimeUsesMultiplier>0)
        expires((mBlueprint->mMaxRadius/mBlueprint->mMuzzleVelocity)*mBlueprint->mProjectileLifetimeUsesMultiplier);
    if (mTarget.mEntity.Get() && mBlueprint->mReTargetOnMiss && mAttacker)
        mAttacker->Monitor(*this,p);
    return p;
}
} // namespace Moho