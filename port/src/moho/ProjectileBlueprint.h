#pragma once
#include "EntityBlueprint.h"

namespace Moho {
class CMersenneTwister;
class CRandomStream;

struct RProjectileBlueprintDefense {
    float mHealth=1;
    float mMaxHealth=1;
};

struct RProjectileBlueprintDisplay {
    RResId mMeshBlueprint;
    float mUniformScale=0;
    float mMeshScaleRange=0;
    float mMeshScaleVelocity=0;
    float mMeshScaleVelocityRange=0;
    float mCameraFollowTimeout=1;
    float mStrategicIconSize=1;
    bool mStrategicIconIgnoreIntel=false;
    bool mCameraFollowsProjectile=false;
};

struct RProjectileBlueprintPhysics {
    float mDetonateAboveHeight=0;
    float mDetonateBelowHeight=0;
    float mTurnRate=0;
    float mTurnRateRange=0;
    float mLifetime=15;
    float mLifetimeRange=0;
    float mInitialSpeed=1;
    float mInitialSpeedRange=0;
    float mMaxSpeed=0;
    float mMaxSpeedRange=0;
    float mAcceleration=0;
    float mAccelerationRange=0;
    float mPositionX=0;
    float mPositionY=0;
    float mPositionZ=0;
    float mPositionXRange=0;
    float mPositionYRange=0;
    float mPositionZRange=0;
    float mDirectionX=0;
    float mDirectionY=1;
    float mDirectionZ=0;
    float mDirectionXRange=1.5f;
    float mDirectionYRange=0;
    float mDirectionZRange=1.5f;
    float mRotationalVelocity=0;
    float mRotationalVelocityRange=0;
    float mMaxZigZag=0;
    float mZigZagFrequency=0;
    int mMinBounceCount=0;
    int mMaxBounceCount=0;
    float mBounceVelDamp=.5f;
    bool mDestroyOnWater=true;
    bool mRealisticOrdinance=false;
    bool mStraightDownOrdinance=false;
    bool mCollideSurface=true;
    bool mCollideEntity=true;
    bool mCollideProjectile=false;
    bool mTrackTarget=false;
    bool mTrackTargetGround=false;
    bool mMustHitAssignedTarget=false;
    bool mVelocityAlign=true;
    bool mStayUpright=false;
    bool mLeadTarget=true;
    bool mStayUnderwater=false;
    bool mUseGravity=true;
};

struct RPropBlueprintDisplay {
    RResId mMeshBlueprint;
    float mUniformScale=1;
};

struct RPropBlueprintDefense {
    float mMaxHealth=1;
    float mHealth=1;
};

struct RPropBlueprintEconomy {
    float mEnergyValue=0;
    float mMassValue=0;
    float mReclaimTime=5;
    std::string mAssociatedUnitBP;
};

struct RPropBlueprintPhysics {
    bool mBlockPath=false;
    bool mDestructable=false;
};

class RProjectileBlueprint : public REntityBlueprint {
public:
    RProjectileBlueprint(const std::string& name,ISpec* spec);                  // 0x5785a0
    gpg::RType* GetClass() const override;                                     // 0x5783f0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x578410
    void PostLoad() override;                                                 // 0x578710
    void PostLoad(ResourceFactoryHost&,BatchTextureCache&);

    gpg::Vector3 Position(CMersenneTwister&) const;                            // 0x5792c0
    gpg::Vector3 Direction(CMersenneTwister&) const;                           // 0x5793e0
    double Lifetime(CMersenneTwister&) const;                                  // 0x579500
    double InitialSpeed(CMersenneTwister&) const;                              // 0x579560
    double MaxSpeed(CMersenneTwister&) const;                                  // 0x5795c0
    double Acceleration(CMersenneTwister&) const;                              // 0x579620
    double TurnRate(CMersenneTwister&) const;                                  // 0x579680
    double MeshScale(CMersenneTwister&) const;                                 // 0x5796e0
    double MeshScaleVelocity(CMersenneTwister&) const;                         // 0x579740
    gpg::Vector3 RotationalVelocity(CRandomStream&) const;                     // 0x5797a0

    std::string mDevStatus;
    RProjectileBlueprintDefense mDefense;
    RProjectileBlueprintDisplay mDisplay;
    RProjectileBlueprintPhysics mPhysics;
private:
    void ResolveResources();
};

class RPropBlueprint : public REntityBlueprint {
public:
    RPropBlueprint(const std::string& name,ISpec* spec);                        // 0x57a0e0
    gpg::RType* GetClass() const override;                                     // 0x57a0a0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x57a0c0
    void PostLoad() override;                                                 // 0x57a270
    void PostLoad(ResourceFactoryHost&,BatchTextureCache&);

    RPropBlueprintDisplay mDisplay;
    RPropBlueprintDefense mDefense;
    RPropBlueprintEconomy mEconomy;
    RPropBlueprintPhysics mPhysics;
};

void PROJECTILE_RegisterReflection();
} // namespace Moho
