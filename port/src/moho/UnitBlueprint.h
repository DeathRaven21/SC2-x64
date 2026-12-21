#pragma once
#include "AnimTreeBlueprint.h"
#include "EntityBlueprint.h"
#include "EntityCategory.h"
#include "SMinMax.h"
#include "UnitEnums.h"

namespace Moho {
class CMersenneTwister;
class RWeaponBlueprint;

struct RUnitBlueprintGeneral {
    ERuleBPUnitCommandCaps mCommandCaps{};
    ERuleBPUnitToggleCaps mToggleCaps{};
    RResId mUpgradesTo;
    RResId mUpgradesFrom{"none"};
    RResId mUpgradesFromBase{"none"};
    RResId mSeedUnit;
    float mCapCost=1;
    float mExperienceDistanceThreshold=20;
    float mJumpCooldown=0;
    float mJumpRange=0;
    float mMoveEnergyCost=0;
    float mTeleportCooldown=0;
    float mTeleportRange=0;
    // x86 leaves the three build-icon keys untouched until a blueprint supplies them.
    unsigned mBuildIconIndex=0;
    unsigned mBuildIconPage=0;
    unsigned mBuildIconSortPriority=0;
    unsigned mExperienceGainMultiplier=1;
    unsigned mExperienceValue=0;
    bool mEarnXPFromCombat=true;
    int mQuickSelectPriority=0;
    int mSelectionPriority=1;
    int mTrackedDamageDecayThreshold=150;
    ERuleBPUnitExperienceType mExperienceType=RULEUET_ByContribution;
    bool mEnvironmental=false;
    bool mUseInitialRally=true;
    bool mSelectionIgnoreChildren=false;
    std::string mExperienceTable;
    std::string mFactionName;
    std::string mSelectionGroup;
};

struct RUnitBlueprintDisplay {
    float mUniformScale=1;
    RResId mMeshBlueprint;
    RResId mIconName;
    bool mHideHoverBox=false;
    bool mHideLifebars=false;
    bool mSpawnRandomRotation=false;
    std::string mDisplayName;
    std::string mPlaceholderMeshName;
    std::string mBuildAttachBone;
    std::vector<RResId> mMeshBlueprintVarieties;
    std::vector<std::string> mSimulationBones;
};

struct RUnitBlueprintPhysics {
    float mAttackElevation=0;
    float mBackUpDistance=-1;
    float mBankingSlope=0;
    float mCatchUpAcc=0;
    float mDiveSurfaceSpeed=1;
    float mElevation=0;
    float mFuelRechargeRate=0;
    float mFuelUseTime=0;
    float mGroundCollisionOffset=0;
    float mHexSelectionSize=0;
    float mLayerChangeOffsetHeight=-0.1f;
    float mLayerTransitionDuration=0;
    float mMaxAcceleration=0;
    float mMaxBrake=0;
    float mMaxGroundVariation=1;
    float mMaxSpeed=0;
    float mMaxSpeedReverse=-1;
    float mMaxSteerForce=0;
    float mMeshExtentsX=0;
    float mMeshExtentsY=0;
    float mMeshExtentsZ=0;
    float mRollDamping=0.5f;
    float mRollStability=0.2f;
    float mRotateOnSpotThreshold=0.5f;
    float mSkirtOffsetX=0;
    float mSkirtOffsetZ=0;
    float mSkirtSizeX=0;
    float mSkirtSizeZ=0;
    float mTurnFacingRate=0;
    float mTurnRadius=5;
    float mTurnRate=0;
    float mWobbleFactor=0;
    float mWobbleSpeed=0;
    ERuleBPUnitMovementType mAltMotionType=RULEUMT_None;
    ELayer mBuildOnLayerCaps=LAYER_None;
    ERuleBPUnitBuildRestriction mBuildRestriction=RULEUBR_None;
    ERuleBPUnitMovementType mMotionType=RULEUMT_None;
    int mCollisionPushClass=2;
    bool mCollisionPushable=true;
    bool mCollisionSoftResolve=false;
    bool mOccupyGround=false;
    bool mRotateBodyWhileMoving=false;
    bool mRotateOnSpot=true;
    bool mSinkLower=false;
    bool mStandUpright=false;
    bool mCanIgnoreWaterBuildCap=false;
    std::vector<float> mOccupyRects;
    std::vector<float> mRaisedPlatforms;
    const SFootprint* mFootprint=nullptr;
    const SFootprint* mAltFootprint=nullptr;
    void PostLoad(RUnitBlueprint&);                                           // 0x5922f0
};

struct RUnitBlueprintAir {
    bool mBankForward=false;
    bool mBreakOffIfNearNewTarget=false;
    bool mCanFly=false;
    bool mCirclingDirChange=true;
    bool mCirclingOrientTowardsTarget=true;
    bool mFlyInWater=false;
    bool mHoverOverAttack=false;
    bool mWinged=false;
    float mAutoLandTime=0;
    float mBankFactor=0.5f;
    float mBreakOffTrigger=0;
    float mBreakOffDistance=0;
    float mBombDropThreshold=1.5f;
    float mCirclingAirSpeed=3;
    float mCirclingElevationChangeRatio=0.25f;
    float mCirclingFlightChangeFrequency=2;
    float mCirclingRadiusChangeMaxRatio=0.9f;
    float mCirclingRadiusChangeMinRatio=0.6f;
    float mCirclingRadiusVsAirMult=1;
    float mCirclingTurnMult=3;
    float mCombatTurnSpeed=1;
    float mEngageDistance=0;
    float mKMove=1;
    float mKMoveDamping=1;
    float mKLift=1;
    float mKLiftDamping=1;
    float mKTurn=3;
    float mKTurnDamping=3;
    float mKRoll=3;
    float mKRollDamping=3;
    float mMaxAirspeed=0;
    float mMinAirspeed=0;
    float mLiftFactor=5;
    float mPredictAheadForBombDrop=0;
    float mRandomBreakOffDistanceMult=1.2f;
    float mRandomMinChangeCombatStateTime=3;
    float mRandomMaxChangeCombatStateTime=6;
    float mStartTurnDistance=0;
    float mSustainedTurnThreshold=10;
    float mTightTurnMultiplier=1;
    float mTransportHoverHeight=0;
    float mTurnSpeed=1;
    void PostLoad(const RUnitBlueprint&);                                     // 0x592070
};

struct RUnitBlueprintTransportBones {
    std::string mTransportType;
    std::vector<std::string> mBones;
};

struct RUnitBlueprintTransport {
    virtual gpg::RType* GetClass() const;
    virtual gpg::RRef GetDerivedObjectRef();

    float mStorageRange=-1;
    float mTeleportTime=-1;
    int mStorageSize=-1;
    int mStorageSlots=0;
    bool mAirClass=false;
    bool mMoveToPickupUnits=false;
    std::string mAttachType;
    std::string mAttachBone;
    std::vector<std::string> mLandingBones;
    std::vector<std::string> mLaunchingBones;
    std::vector<RUnitBlueprintTransportBones> mTransportBoneSets;
};

struct RUnitBlueprintNavigation {
    float mGroundFriction=0.5f;
    float mMaxRepulseForce=-1;
    float mRadius=-1;
    float mRepulseRange=-1;
    float mPathGoalRadius=-1;
    ERuleBPUnitCostFieldSize mCostFieldCategory=RULEUCF_UseRadius;
    unsigned char mFootprintSizeX=0;
    unsigned char mFootprintSizeZ=0;
    bool mDisableOnKilled=true;
    bool mIgnoreNeighbors=false;
    std::vector<unsigned char> mCostStamp;
};

struct RUnitBlueprintAIAttacker {
    float mAttackAlertMaxWait=0;
    float mAttackAlertMinWait=0;
    float mAttackAlertRadius=0;
    float mAttackAngle=0;
    float mAttackScanRadius=0;
    float mAttackReturnRadius=0;
    EFireState mInitialFireState=FIRESTATE_ReturnFire;
    bool mAutoSurfaceToAttack=true;
    bool mNeedUnpack=false;
    bool mRelocateToFire=false;
    bool mRequireFiringTrajectory=true;
    bool mIgnoreAlliances=false;
    std::string mPrimaryWeapon;
};

struct RUnitBlueprintAI {
    RUnitBlueprintAIAttacker mAttacker;
    float mBeaconRange=0;
    float mEscortDefendRadius=10;
    float mEscortFollowRadius=5;
    float mEscortInterruptRadius=10;
    float mGuardReturnRadius=50;
    float mGuardScanRadius=25;
    float mRefuelingMultiplier=1;
    float mRefuelingRepairAmount=20;
    float mRepairConsumeEnergy=2;
    float mRepairConsumeMass=0.5f;
    float mStagingPlatformScanRadius=300;
    float mWanderMinRadius=0;
    float mWanderMaxRadius=0;
    float mWanderMinWaitTime=0;
    float mWanderMaxWaitTime=0;
    bool mShowAssistRangeOnSelect=false;
    bool mRepairBeforeAttack=true;
    std::string mBeaconName;
    std::string mGuardFormationName{"GuardFormation"};
    std::vector<std::string> mTargetBones;
};

struct RUnitBlueprintBuildArmManipulator {
    float mPitchSlew=3;
    float mYawSlew=3;
    std::string mAimBone;
    std::string mPitchBone;
    std::string mYawBone;
    bool mAutoInitiateRepairCommand=true;
};

struct RUnitBlueprintBuild {
    virtual gpg::RType* GetClass() const;
    virtual gpg::RRef GetDerivedObjectRef();

    float mAssistMultiplier=0.33f;
    float mFinishBuildAnimDelay=0;
    float mFinishBuildRolloffDelay=0;
    float mMaxRepairDistance=5;
    float mRepairScanRadius=10;
    float mRepairTargetCheckInterval=3;
    std::vector<RUnitBlueprintBuildArmManipulator> mBuildArmManipulators;
    std::vector<std::string> mBuildModifiersExclusionCategory;
    EntityCategory mExcludedBuildModifiers;
    bool mBuildClearsCommandQueue=false;
    bool mBuildSingle=false;
};

struct RUnitBlueprintDefenseShield {
    float mShieldSize=0;
    float mRegenAssistMult=1;
};

struct RUnitBlueprintDefense {
    int mAirThreatLevel=0;
    float mDamageReductionMultiplier=1;
    int mEconomyThreatLevel=0;
    float mHealth=1;
    float mMaxHealth=1;
    float mRegenRate=0;
    float mRepairRegenRate=10;
    int mSurfaceThreatLevel=0;
    RUnitBlueprintDefenseShield mShield;
    std::string mArmorType{"Default"};
};

struct RUnitBlueprintIntel {
    unsigned mRadarRadius=0;
    unsigned mSonarRadius=0;
    unsigned mOmniRadius=0;
    unsigned mVisionRadius=10;
    unsigned mWaterVisionRadius=10;
    bool mRadarStealth=false;
    bool mSonarStealth=false;
    bool mCloak=false;
    bool mShowIntelOnSelect=false;
    unsigned mRadarStealthFieldRadius=0;
    unsigned mSonarStealthFieldRadius=0;
    unsigned mCloakFieldRadius=0;
    SMinMax<unsigned> mJamRadius{};
    unsigned char mJammerBlips=0;
    SMinMax<unsigned> mSpoofRadius{};
};

struct RUnitBlueprintEconomy {
    float mBuildEnergyCostMultiplier=1;
    float mBuildMassCostMultiplier=1;
    float mBuildRate=1;
    float mBuildTime=0;
    float mBuildTimeMultiplier=1;
    float mCaptureRate=1;
    float mCaptureTimeMult=1;
    float mInitialRallyX=0;
    float mInitialRallyZ=5;
    float mSacrificeCaptureTimeMult=1;
    float mEnergyValue=0;
    float mMassValue=0;
    float mMaxBuildDistance=5;
    float mMaxCaptureDistance=10;
    float mProductionPerSecondEnergy=0;
    float mProductionPerSecondMass=0;
    float mProductionPerSecondResearch=0;
    float mReclaimRate=1;
    float mRepairRate=1;
    float mStorageEnergy=0;
    float mStorageMass=0;
    int mBuildUnit1Count=0;
    int mBuildUnit2Count=0;
    bool mNaturalProducer=false;
    bool mNeedToFaceTargetToBuild=false;
    std::vector<std::string> mBuildableCategory;
    std::vector<std::string> mRebuildBonusIds;
    EntityCategory mBuildable;
    std::string mBuildUnit1;
    std::string mBuildUnit2;
};

struct RUnitBlueprintCostume {
    bool mEnabled=false;
    std::vector<std::string> mDefaultSets;
    std::vector<std::string> mRequiredCostumeCategories;
};

struct RUnitBlueprintUpgradeInfo {
    ERuleBPUnitUpgradeType mERUpgrade=RULEUUT_None;
    bool mEnabled=true;
    std::vector<std::string> mUpgradeUnits;
};

struct RUnitBlueprintVendor {
    int mOpenRange=0;
    bool mAutoVend=false;
    bool mKillWhenUsed=false;
    std::string mVendorName;
};

struct RUnitBlueprintAbilityInfo {
    std::string mBlueprint;
    std::string mSlot;
};

class RUnitBlueprint : public REntityBlueprint {
public:
    RUnitBlueprint(const std::string& name,ISpec* spec);                       // 0x590ad0
    gpg::RType* GetClass() const override;                                     // 0x5a7670
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x5a7630
    void PostLoad() override;                                                 // 0x5916a0
    void PostLoad(ResourceFactoryHost&,BatchTextureCache&);
    bool Query10() const override { return mPhysics.mMotionType!=RULEUMT_None; }
    RUnitBlueprint* AsUnit() override { return this; }                         // 0x5a7610
    RResId ChooseMesh(CMersenneTwister*) const;                               // 0x591940
    gpg::Rect2f SkirtBounds(SCoordsVec2) const;                               // 0x591b20
    gpg::Rect2i FootprintBounds(SCoordsVec2) const;                           // 0x591c50

    RAnimTreeBlueprint mAnimTree;
    RUnitBlueprintAI mAI;
    RUnitBlueprintAir mAir;
    RUnitBlueprintBuild mBuild;
    RUnitBlueprintCostume mCostume;
    RUnitBlueprintDefense mDefense;
    RUnitBlueprintDisplay mDisplay;
    RUnitBlueprintEconomy mEconomy;
    RUnitBlueprintGeneral mGeneral;
    RUnitBlueprintIntel mIntel;
    RUnitBlueprintPhysics mPhysics;
    RUnitBlueprintTransport mTransport;
    RUnitBlueprintNavigation mNavigation;
    RUnitBlueprintVendor mVendor;
    std::vector<RUnitBlueprintAbilityInfo> mAbilities;
    std::vector<RResId> mWeapons;
    std::vector<RWeaponBlueprint*> mResolvedWeapons;
    std::vector<RUnitBlueprintUpgradeInfo> mUpgrades;
private:
    void FinishLoading();
};

void UNIT_RegisterBlueprintReflection();
} // namespace Moho
