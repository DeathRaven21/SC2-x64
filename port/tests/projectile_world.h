#pragma once
#include "../src/moho/Projectile.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "projlaunch_fixture.h"
#include "entity_class_world.h"

namespace projlaunch {
using namespace Moho;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct NativeWorld : entityclass::World {
    Army teams[2];
    CRandomStream stream;
    Unit owner{&sim};
    Entity launcher{&sim},target{&sim};
    Projectile parent;
    NativeWorld() {
        Projectile::RegisterReflection();
        teams[0].mConstant.mIndex=0;
        teams[1].mConstant.mIndex=1;
        sim.mArmies={teams,teams+1};
        sim.mRandom=&stream;
        sim.mMap=&terrain;
        owner.mConstant.mBlueprint=&unit;
        shot.mSource="/projectiles/shot_proj.bp";
        shot.mScriptModule="/projectile.lua";
        shot.mScriptClass="TypeClass";
        Check(!vm.Run(script,"@launch"));
    }
    void Configure(const Sample& v) {
        terrain.SetWater(v.water,5.25f);
        sim.mPhysConstants->mGravity={v.gravity[0],v.gravity[1],v.gravity[2]};
        sim.mTick=int(v.tick);
        stream=CRandomStream(v.seed);
        unit.mAir.mPredictAheadForBombDrop=v.ahead;
        shot.mDefense={117.f,219.f};
        auto& d=shot.mDisplay;
        d.mUniformScale=v.scale[0];d.mMeshScaleRange=v.scale[1];
        d.mMeshScaleVelocity=v.scale[2];d.mMeshScaleVelocityRange=v.scale[3];
        d.mCameraFollowTimeout=v.scale[4];d.mCameraFollowsProjectile=v.follow;
        auto& p=shot.mPhysics;
        p.mTurnRate=v.attrs[2];p.mTurnRateRange=v.attrs[3];
        p.mLifetime=v.attrs[4];p.mLifetimeRange=v.attrs[5];
        p.mInitialSpeed=v.attrs[6];p.mInitialSpeedRange=v.attrs[7];
        p.mMaxSpeed=v.attrs[8];p.mMaxSpeedRange=v.attrs[9];
        p.mAcceleration=v.attrs[10];p.mAccelerationRange=v.attrs[11];
        p.mRotationalVelocity=v.attrs[24];p.mRotationalVelocityRange=v.attrs[25];
        p.mMinBounceCount=v.lo;p.mMaxBounceCount=v.hi;p.mBounceVelDamp=v.attrs[30];
        auto* f=v.flags;
        p.mDestroyOnWater=f[0];p.mRealisticOrdinance=f[1];p.mStraightDownOrdinance=f[2];
        p.mCollideSurface=f[3];p.mCollideEntity=f[4];p.mCollideProjectile=f[5];
        p.mTrackTarget=f[6];p.mTrackTargetGround=f[7];p.mMustHitAssignedTarget=f[8];
        p.mVelocityAlign=f[9];p.mStayUpright=f[10];p.mLeadTarget=f[11];
        p.mStayUnderwater=f[12];p.mUseGravity=f[13];
    }
};
} // namespace projlaunch