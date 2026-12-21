#pragma once
#include "Blueprint.h"
#include "EntityCategory.h"
#include "ResourceId.h"
#include "SimulationEnums.h"
#include <limits>
#include <map>
#include <vector>

namespace Moho {
class CRandomStream;

enum ERuleBPWeaponBallisticArc : int { RULEUBA_None=0,RULEUBA_LowArc=1,RULEUBA_HighArc=2 };
enum ERuleBPWeaponTargetType : int { RULEWTT_Unit=0,RULEWTT_Projectile=1,RULEWTT_Prop=2 };
enum WeaponRangeCategory : int {
    UWRC_Undefined=0,UWRC_DirectFire=1,UWRC_IndirectFire=2,UWRC_AntiAir=3,
    UWRC_AntiNavy=4,UWRC_Countermeasure=5,UWRC_Maximum=6
};

class RWeaponBlueprintAmmo {                                                  // 0x5a8020
public:
    float mBuildTime=10,mEnergyCost=0,mMassCost=0;
    int mInitialStored=0,mMaxStorage=0;
};

class RWeaponBlueprintFireCaps {                                              // 0x5a7800
public:
    void PostLoad();                                                          // 0x5a7940
    ELayer Get(ELayer layer) const;                                           // 0x5a7ab0
    std::string mAir,mLand,mSeabed,mSub,mWater;
    std::map<ELayer,ELayer> mLayers;
};

class RWeaponBlueprintDisallow {
public:
    explicit RWeaponBlueprintDisallow(ISpec* spec) : mSpec(spec) {}             // 0x5a7ae0
    void PostLoad();                                                          // 0x5a7c50
    EntityCategory Get(ELayer layer) const;                                   // 0x5a7f60
    std::string mAir,mLand,mSeabed,mSub,mWater,mDefault;
    ISpec* mSpec;
    std::map<ELayer,EntityCategory> mLayers;
};

class RWeaponBlueprint : public RBlueprint {
public:
    RWeaponBlueprint(const std::string& name,ISpec* spec)                       // 0x5a8050
        : RBlueprint(name,spec),mTargetRestrictByLayer(spec) {}
    gpg::RType* GetClass() const override;                                     // 0x5acb40
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x5acb00
    void PostLoad() override;                                                // 0x5a8990
    double MuzzleVelocity(float distance,CRandomStream* rng) const;            // 0x5a8920

    RResId mProjectileId;
    ERuleBPWeaponBallisticArc mBallisticArc=RULEUBA_None;
    WeaponRangeCategory mRangeCategory=UWRC_Undefined;
    EPathMoveType mTargetPathType=PMT_Count;
    ERuleBPWeaponTargetType mTargetType=RULEWTT_Unit;
    RWeaponBlueprintAmmo mAmmo;
    int mAttackGroundTries=3;
    float mBombDropThreshold=1.5f,mCriticalChance=0,mCriticalDamageMultiplier=2;
    float mDamage=0,mDamageAreaDamage=0,mDamageRadius=0,mEffectiveRadius=-1,mFiringRandomness=0;
    float mHeadingArcCenter=0,mHeadingArcRange=180,mFiringTolerance=0.01f;
    float mHoverOverAttackRange=0,mKnockbackForce=0;
    float mMaxHeightDiff=std::numeric_limits<float>::infinity();                // 0x106a060
    float mMaxRadius=0,mMaximumBeamLength=0,mMinRadius=0;
    float mMuzzleVelocity=0,mMuzzleVelocityRandom=0,mMuzzleVelocityReduceDistance=0;
    float mProjectileLifetime=0,mProjectileLifetimeUsesMultiplier=0;
    int mProjectilesPerOnFire=1;
    float mRateOfFire=1,mRequiresEnergy=0,mRequiresMass=0,mSlavedToBodyArcRange=1;
    float mStunChance=0,mStunDuration=1,mTargetCheckInterval=3,mTrackingRadius=1;
    bool mAboveWaterFireOnly=false,mAboveWaterTargetsOnly=false,mAlwaysRecheckTarget=true;
    bool mAutoInitiateAttackCommand=false,mAutoInitiateAttackOnPatrol=false,mBeamPenetrates=false;
    bool mBelowWaterFireOnly=false,mBelowWaterTargetsOnly=false,mCannotAttackGround=false;
    bool mChooseClosest=false,mCollideFriendly=false,mDummyWeapon=false,mIgnoreIfDisabled=false;
    bool mInitiallyDisabled=false,mIsMelee=false,mLeadTarget=true,mManualFire=false;
    bool mMarkProjectileTargets=false,mNeedToComputeBombDrop=false,mNeedPrep=false;
    bool mNukeWeapon=false,mAntiNukeWeapon=false,mPrefersNonPrimaryWeaponTarget=false;
    bool mPrefersPrimaryWeaponTarget=false,mPrefersUniqueTarget=false,mRequiresAmmo=false;
    bool mRequiresUniqueTarget=false,mReTargetOnMiss=false,mSlavedToBody=false;
    bool mStopOnPrimaryWeaponBusy=false,mTurreted=false,mUseFiringSolutionInsteadOfAimBone=false;
    bool mValidateFiringTrajectory=false,mWeaponUnpacks=false,mWeaponUnpackLocksMotion=false;
    bool mYawOnlyOnTarget=false;
    RWeaponBlueprintFireCaps mFireTargetLayerCaps;
    RWeaponBlueprintDisallow mTargetRestrictByLayer;
    std::string mDamageAreaType="Normal",mDamageType="Normal";
    std::string mDisplayName,mLabel,mScriptModule,mScriptClass,mTargetRestrictDisallow,mTargetRestrictOnlyAllow;
    std::string mUIMinRangeVisualId,mUIMaxRangeVisualId;
    std::vector<std::string> mTargetPriorities;
    // Forwarded at 0x7dfb40 via Projectile construction to RMeshBlueprint::mUnknown84.
    // 0x5b24d7 computes MuzzleSalvoSize times the Lua length of RackBones.
    int mSalvoSize=1;
};

void WEAPON_RegisterReflection();

} // namespace Moho
