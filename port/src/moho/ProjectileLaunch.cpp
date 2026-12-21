#include "Projectile.h"
#include "EntityDB.h"
#include "EntityMesh.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "GridLine.h"
#include "LuaVectorMath.h"
#include "PhysBody.h"
#include "ProjectileBlueprint.h"
#include "SharedRandom.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>

namespace Moho {
namespace {
void Discard(Projectile& shot) {
    MarkDestroyed(shot);
    if (shot.mThread) shot.mThread->PopTask();
}

gpg::Vector3 InitialVelocity(Projectile& shot,const ProjectileLaunch& launch) {
    const auto& bp=*shot.GetProjectileBlueprint();
    auto& random=shot.mSim->mRandom->mTwister;
    auto* launcher=shot.Launcher();
    if (!bp.mPhysics.mRealisticOrdinance || !launcher) {
        auto [w,x,y,z]=launch.pose.rotation;
        gpg::Vector3 forward{(y*w+z*x)*2.f,(z*y-x*w)*2.f,1.f-(y*y+x*x)*2.f};
        return forward*float(bp.InitialSpeed(random));
    }

    auto velocity=launcher->GetVelocity()*10.f;
    auto& target=shot.mTarget;
    if (auto* unit=launcher->AsUnit();target.IsValid() && unit) {
        auto pos=target.Position(false);
        auto* type=unit->GetUnitBlueprint();
        float ahead=type ? type->mAir.mPredictAheadForBombDrop:0.f;
        if (ahead>0 && launch.target.IsMobile()) {
            if (auto* aim=target.Resolve()) pos=PredictPosition(aim->AsUnit(),ahead);
            else Discard(shot);
        }
        auto from=launcher->mVariable.mTransform28.position;
        gpg::Vector3 v{pos.x-from.x,0,pos.z-from.z};
        float length=float(draw::Sqrt(velocity.x*velocity.x+velocity.y*velocity.y+velocity.z*velocity.z));
        draw::SetMagnitude(v,length);
        // Preserve the two subtract/add roundings in the original.
        velocity=velocity+(v-velocity);
    }
    float spread=bp.mPhysics.mRotationalVelocityRange;
    if (spread>0.f) {
        velocity.x=float(RandomRange(random,-spread,spread)+velocity.x);
        velocity.z=float(RandomRange(random,-spread,spread)+velocity.z);
    }
    return velocity;
}
} // namespace

void Projectile::Launch(const ProjectileLaunch& data) {
    auto& sim=*mSim;
    auto& random=*sim.mRandom;
    auto& rng=random.mTwister;
    const auto& bp=*GetProjectileBlueprint();
    const auto& physics=bp.mPhysics;
    mGravity=sim.mPhysConstants->mGravity*float(physics.mUseGravity);
    mRotationalVelocity=bp.RotationalVelocity(random);
    mBounceVelDamp=physics.mBounceVelDamp;
    mDamage=gpg::LoadX87(data.damage);
    mDamageRadius=gpg::LoadX87(data.damageRadius);
    mAcceleration=float(bp.Acceleration(rng));
    mMaxSpeed=float(bp.MaxSpeed(rng));
    mTurnRate=float(bp.TurnRate(rng));
    mLauncher.Set(&data.launcher);
    mDamageType=data.damageType;
    mAttributes=CProjectileAttributes(bp);
    mCollideFriendly=data.collideFriendly;
    mCollideProjectile=physics.mCollideProjectile;
    mDestroyOnWater=physics.mDestroyOnWater;
    mCollideSurface=physics.mCollideSurface;
    mCollideEntity=physics.mCollideEntity;
    mLeadTarget=physics.mLeadTarget;
    mStayUnderwater=physics.mStayUnderwater;
    mStayUpright=physics.mStayUpright;
    mTrackTarget=physics.mTrackTarget;
    mVelocityAlign=physics.mVelocityAlign;
    SetTarget(data.target);
    const int ticks=RoundToInt(float(bp.Lifetime(rng)*10.0));
    mExpirationTick=int(unsigned(sim.mTick)+unsigned(ticks));
    if (auto* parent=data.launcher.AsProjectile()) mLauncher.Set(parent->Launcher());
    mUnknown1A0=true;
    mVariable.mUnknown118=true;
    CallEntityMethod(*this,"OnPreCreate");

    mBounces=int(rng.Integer(physics.mMinBounceCount,physics.mMaxBounceCount));
    mVelocity=InitialVelocity(*this,data);
    float scale=float(bp.MeshScale(rng));
    mVariable.mUnknown0C={scale,scale,scale};
    mDirty.MoveToTailOf(&sim.mDirty);
    float delta=float(bp.MeshScaleVelocity(rng));
    mScaleVelocity={delta,delta,delta};
    mPendingCoords=mVariable.mTransform28=mVariable.mTransform44=VTransform::Load(data.pose);
    mVariable.mUnknown1C[1]=gpg::LoadX87(bp.mDefense.mHealth);
    mVariable.mUnknown1C[0]=gpg::LoadX87(bp.mDefense.mMaxHealth);
    if (mTrackTarget) {
        if (!mTarget.IsValid()) {
            Discard(*this);
            return;
        }
        if (auto* e=mTarget.mEntity.Get()) {
            auto layer=e->mVariable.mLayer;
            mGroundTarget=layer!=LAYER_Air && layer!=LAYER_Sub;
        }
        mTargetPosition=mTarget.Position(false);
    }
    mUnderwater=sim.mMap->WaterElevation()>data.pose.position.y;
    ChangeEntityLayer(*this,mUnderwater ? LAYER_Water:LAYER_Air);
    SetEntityMesh(*this,bp.mDisplay.mMeshBlueprint,nullptr,true,data.salvoSize);
    if (mUnderwater && mDestroyOnWater) Discard(*this);
    else CallEntityMethod(*this,"OnCreate",mUnderwater);
    if (physics.mTrackTargetGround) {
        // 0x15a0514 is the zero vector for a missing target.
        auto point=mTarget.mType==STITARGET_None ? gpg::Vector3{}:mTarget.Position(false);
        if (HasCoordinates(point)) {
            point.y=sim.mMap->SurfaceHeight(point.x,point.z);
            SetTarget(SCommandTarget(point));
        }
    }
    if (bp.mDisplay.mCameraFollowsProjectile)
        FollowProjectile(sim,{data.launcher.mConstant.mEntity,mConstant.mEntity,
                              bp.mDisplay.mCameraFollowTimeout});
}

void FollowProjectile(Sim& sim,const ProjectileCameraFollow& camera) {
    sim.mProjectileCameras.push_back(camera);                                  // 0x7907c0
}

std::unique_ptr<Projectile> CreateProjectile(RProjectileBlueprint* blueprint,const ProjectileLaunch& data) {
    if (!blueprint) return {};
    auto& sim=data.sim;
    auto* db=sim.mEntities;
    if (!db || !sim.mRandom || !sim.mMap || !sim.mPhysConstants)
        throw std::logic_error("incomplete projectile simulation");
    auto army=data.army ? data.army->mConstant.mIndex:0xffu;
    auto id=db->Allocate((0x100u|army)<<20);
    std::unique_ptr<Projectile> p;
    try {
        p.reset(new Projectile(sim,*blueprint,id));
    } catch (...) {
        // A constructor can fail before Entity::Activate binds the slot.
        // Activated entities have already returned their ID in ~Entity.
        for (auto& item:db->ByType(1)) {
            if (item.first==id.value && !item.second) {
                db->Release(id);
                break;
            }
        }
        throw;
    }
    p->Launch(data);
    return p;
}
} // namespace Moho
