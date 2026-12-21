#include "UnitBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "gpg/RVectorType.h"
#include <cstddef>

namespace Moho {
namespace {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void GeneralFields(BlueprintType<RUnitBlueprintGeneral>& type) {
    using T=RUnitBlueprintGeneral;
    type.Field<ERuleBPUnitCommandCaps>("CommandCaps",offsetof(T,mCommandCaps),
        "Command capability flags for this unit");
    type.Field<ERuleBPUnitToggleCaps>("ToggleCaps",offsetof(T,mToggleCaps),
        "Command capability flags for this unit");
    type.Field<RResId>("UpgradesTo",offsetof(T,mUpgradesTo),
        "What unit, if any, does this unit upgrade to.");
    type.Field<RResId>("UpgradesFrom",offsetof(T,mUpgradesFrom),
        "What unit, if any, was this unit upgrade from.");
    type.Field<RResId>("UpgradesFromBase",offsetof(T,mUpgradesFromBase),
        "What unit, if any, was this unit upgrade from base.");
    type.Field<RResId>("SeedUnit",offsetof(T,mSeedUnit),
        "What unit, if any, was this unit seeded from.");
    type.Field<float>("CapCost",offsetof(T,mCapCost),
        "Cost of unit towards unit cap");
    type.Field<float>("ExperienceDistanceThreshold",offsetof(T,mExperienceDistanceThreshold),
        "How close unit must be to receive experience");
    type.Field<float>("JumpCooldown",offsetof(T,mJumpCooldown),
        "Cooldown time between jump usage.");
    type.Field<float>("JumpRange",offsetof(T,mJumpRange),
        "Determines max range of a unit's jump command.");
    type.Field<float>("MoveEnergyCost",offsetof(T,mMoveEnergyCost),
        "Energy cost required to move a unit with a jump or teleport command.");
    type.Field<float>("TeleportCooldown",offsetof(T,mTeleportCooldown),
        "Cooldown time between teleport usage.");
    type.Field<float>("TeleportRange",offsetof(T,mTeleportRange),
        "Determines max range of a unit's teleport ability");
    type.Field<unsigned>("BuildIconIndex",offsetof(T,mBuildIconIndex),
        "This refers to the build wheel icon location (gamepad only)");
    type.Field<unsigned>("BuildIconPage",offsetof(T,mBuildIconPage),
        "This refers to the build wheel page this unit appears on (gamepad only)");
    type.Field<unsigned>("BuildIconSortPriority",offsetof(T,mBuildIconSortPriority),
        "This affects the order on build strip interface this unit appears at (keyboard/mouse only)");
    type.Field<unsigned>("ExperienceGainMultiplier",offsetof(T,mExperienceGainMultiplier),
        "Experience multiplier that this unit uses for experience gained.");
    type.Field<unsigned>("ExperienceValue",offsetof(T,mExperienceValue),
        "Experience value that this unit is worth when killed.");
    type.Field<bool>("EarnXPFromCombat",offsetof(T,mEarnXPFromCombat),
        "Whether this unit earns XP from combat or not.");
    type.Field<int>("QuickSelectPriority",offsetof(T,mQuickSelectPriority),
        "Indicates unit has it's own avatar button in the quick select interface, and it's sorting priority");
    type.Field<int>("SelectionPriority",offsetof(T,mSelectionPriority),
        "Determines if a unit will be selected in a drag selection, only the highest priority units will get selected (1 is highest)");
    type.Field<int>("TrackedDamageDecayThreshold",offsetof(T,mTrackedDamageDecayThreshold),
        "How long tracked damage is considered valid");
    type.Field<ERuleBPUnitExperienceType>("ExperienceType",offsetof(T,mExperienceType),
        "Method to distribute experience when this unit is killed");
    type.Field<bool>("Environmental",offsetof(T,mEnvironmental),
        "Determines if this unit is an environmental unit");
    type.Field<bool>("UseInitialRally",offsetof(T,mUseInitialRally),
        "Determines whether a factory should use a rally point.");
    type.Field<bool>("SelectionIgnoreChildren",offsetof(T,mSelectionIgnoreChildren),
        "Determines whether children of this unit should be automatically selected, for example: units built by a factory.");
    type.Field<std::string>("ExperienceTable",offsetof(T,mExperienceTable),
        "Experience table lookup key.");
    type.Field<std::string>("FactionName",offsetof(T,mFactionName),
        "Name of the faction that this unit belongs to");
    type.Field<std::string>("SelectionGroup",offsetof(T,mSelectionGroup),
        "The selection group, if any, this unit belongs to.");
}

void DisplayFields(BlueprintType<RUnitBlueprintDisplay>& type) {
    using T=RUnitBlueprintDisplay;
    type.Field<float>("UniformScale",offsetof(T,mUniformScale),
        "Uniform scale to be applied to mesh");
    type.Field<RResId>("MeshBlueprint",offsetof(T,mMeshBlueprint),
        "Mesh blueprint we use for display");
    type.Field<RResId>("IconName",offsetof(T,mIconName),
        "Name of icon to use for the unit");
    type.Field<bool>("HideHoverBox",offsetof(T,mHideHoverBox),
        "Hide mouse over hover box if true");
    type.Field<bool>("HideLifebars",offsetof(T,mHideLifebars),
        "Hide lifebars if true");
    type.Field<bool>("SpawnRandomRotation",offsetof(T,mSpawnRandomRotation),
        "Spawn with a small random rotation");
    type.Field<std::string>("DisplayName",offsetof(T,mDisplayName),
        "Displayed name of unit");
    type.Field<std::string>("PlaceholderMeshName",offsetof(T,mPlaceholderMeshName),
        "Name of placeholder mesh to use for the unit when normal mesh isn't available");
    type.Field<std::string>("BuildAttachBone",offsetof(T,mBuildAttachBone),
        "Units build bone");
    type.Field<std::vector<RResId>>("MeshBlueprintVarieties",offsetof(T,mMeshBlueprintVarieties),
        "List of mesh blueprints to choose from at random instead");
    type.Field<std::vector<std::string>>("SimulationBones",offsetof(T,mSimulationBones),
        "List of bones that are sampled on the Simulation. e.g. bones used by animation manipulators, effect attachments to animated skeletons.");
}

void PhysicsFields(BlueprintType<RUnitBlueprintPhysics>& type) {
    using T=RUnitBlueprintPhysics;
    type.Field<float>("AttackElevation",offsetof(T,mAttackElevation),
        "Preferred attack height when attacking ground targets... used by dive bombers");
    type.Field<float>("BackUpDistance",offsetof(T,mBackUpDistance),
        "Distance that the unit will just back up if it's easier to do so");
    type.Field<float>("BankingSlope",offsetof(T,mBankingSlope),
        "How much the unit banks in corners (negative to lean outwards)");
    type.Field<float>("CatchUpAcc",offsetof(T,mCatchUpAcc),
        "Acceleration to allow unit to catch up to the target when it starts to drift");
    type.Field<float>("DiveSurfaceSpeed",offsetof(T,mDiveSurfaceSpeed),
        "Dive/surface speed for the sub units");
    type.Field<float>("Elevation",offsetof(T,mElevation),
        "Preferred height above (-below) land or water surface");
    type.Field<float>("FuelRechargeRate",offsetof(T,mFuelRechargeRate),
        "Unit fuels up at this rate per second");
    type.Field<float>("FuelUseTime",offsetof(T,mFuelUseTime),
        "Unit has fuel for this number of seconds");
    type.Field<float>("GroundCollisionOffset",offsetof(T,mGroundCollisionOffset),
        "Collision with ground offset");
    type.Field<float>("HexSelectionSize",offsetof(T,mHexSelectionSize),
        "");
    type.Field<float>("LayerChangeOffsetHeight",offsetof(T,mLayerChangeOffsetHeight),
        "An offset to the layer change height used during the transition between seabed/water and land");
    type.Field<float>("LayerTransitionDuration",offsetof(T,mLayerTransitionDuration),
        "Transition time in seconds when going from water/land and land/water");
    type.Field<float>("MaxAcceleration",offsetof(T,mMaxAcceleration),
        "Maximum acceleration for the unit");
    type.Field<float>("MaxBrake",offsetof(T,mMaxBrake),
        "Maximum braking acceleration for the unit");
    type.Field<float>("MaxGroundVariation",offsetof(T,mMaxGroundVariation),
        "Maximum elevation difference across skirt for build site");
    type.Field<float>("MaxSpeed",offsetof(T,mMaxSpeed),
        "Maximum speed for the unit");
    type.Field<float>("MaxSpeedReverse",offsetof(T,mMaxSpeedReverse),
        "Maximum speed for the unit in reverse");
    type.Field<float>("MaxSteerForce",offsetof(T,mMaxSteerForce),
        "Maximum steer force magnitude that can be applied to acceleration");
    type.Field<float>("MeshExtentsX",offsetof(T,mMeshExtentsX),
        "");
    type.Field<float>("MeshExtentsY",offsetof(T,mMeshExtentsY),
        "");
    type.Field<float>("MeshExtentsZ",offsetof(T,mMeshExtentsZ),
        "");
    type.Field<float>("RollDamping",offsetof(T,mRollDamping),
        "How much damping there is against rolling motion (1 = no motion at all)");
    type.Field<float>("RollStability",offsetof(T,mRollStability),
        "How stable the unit is against rolling (0 to 1)");
    type.Field<float>("RotateOnSpotThreshold",offsetof(T,mRotateOnSpotThreshold),
        "Threshold for rotate on spot to take effect when moving.");
    type.Field<float>("SkirtOffsetX",offsetof(T,mSkirtOffsetX),
        "Offset of left edge of skirt from left edge of footprint. Should be <= 0.");
    type.Field<float>("SkirtOffsetZ",offsetof(T,mSkirtOffsetZ),
        "Offset of top edge of skirt from top edge of footprint. Should be <= 0.");
    type.Field<float>("SkirtSizeX",offsetof(T,mSkirtSizeX),
        "Unit construction pad Size X for building");
    type.Field<float>("SkirtSizeZ",offsetof(T,mSkirtSizeZ),
        "Unit construction pad Size Z for building");
    type.Field<float>("TurnFacingRate",offsetof(T,mTurnFacingRate),
        "Turn facing damping for the unit, usually used for hover units only");
    type.Field<float>("TurnRadius",offsetof(T,mTurnRadius),
        "Turn radius for the unit, in world units");
    type.Field<float>("TurnRate",offsetof(T,mTurnRate),
        "Turn rate for the unit, in degrees per second");
    type.Field<float>("WobbleFactor",offsetof(T,mWobbleFactor),
        "How much wobbling for the unit while hovering");
    type.Field<float>("WobbleSpeed",offsetof(T,mWobbleSpeed),
        "How fast is the wobble. The faster the less stable looking");
    type.Field<ERuleBPUnitMovementType>("AltMotionType",offsetof(T,mAltMotionType),
        "Alternate method of locomotion");
    type.Field<ELayer>("BuildOnLayerCaps",offsetof(T,mBuildOnLayerCaps),
        "Unit may be built on these layers (only applies to structures");
    type.Field<ERuleBPUnitBuildRestriction>("BuildRestriction",offsetof(T,mBuildRestriction),
        "Special build restrictions (mass deposit, thermal vent, etc)");
    type.Field<ERuleBPUnitMovementType>("MotionType",offsetof(T,mMotionType),
        "Method of locomotion");
    type.Field<int>("CollisionPushClass",offsetof(T,mCollisionPushClass),
        "if push class > neighbor push class, then we push neighbor.");
    type.Field<bool>("CollisionPushable",offsetof(T,mCollisionPushable),
        "When resolving a collision, is this object pushable at all?");
    type.Field<bool>("CollisionSoftResolve",offsetof(T,mCollisionSoftResolve),
        "When resolving a collision, is this object pushed away using 'soft resolve'? If so objects will softly move away from this object.");
    type.Field<bool>("OccupyGround",offsetof(T,mOccupyGround),
        "Does this unit occupy ground?");
    type.Field<bool>("RotateBodyWhileMoving",offsetof(T,mRotateBodyWhileMoving),
        "Ability to rotate body to aim weapon slaved to body while in still in motion");
    type.Field<bool>("RotateOnSpot",offsetof(T,mRotateOnSpot),
        "This unit can tries to rotate on the spot.");
    type.Field<bool>("SinkLower",offsetof(T,mSinkLower),
        "Sink a little lower than the terrain height");
    type.Field<bool>("StandUpright",offsetof(T,mStandUpright),
        "Stands upright regardless of terrain");
    type.Field<bool>("CanIgnoreWaterBuildCap",offsetof(T,mCanIgnoreWaterBuildCap),
        "Allow unit to be affected by ignoring the water build cap");
    type.Field<std::vector<float>>("OccupyRects",offsetof(T,mOccupyRects),
        "Set up the occupy rectangles of the unit that will override the footprint.");
    type.Field<std::vector<float>>("RaisedPlatforms",offsetof(T,mRaisedPlatforms),
        "Raised platoform definition for ground units to move on");
}

void AirFields(BlueprintType<RUnitBlueprintAir>& type) {
    using T=RUnitBlueprintAir;
    type.Field<bool>("BankForward",offsetof(T,mBankForward),
        "True if aircraft banks forward/back as well as sideways");
    type.Field<bool>("BreakOffIfNearNewTarget",offsetof(T,mBreakOffIfNearNewTarget),
        "If our new target is close by then perform break off first to increase distance between the 2");
    type.Field<bool>("CanFly",offsetof(T,mCanFly),
        "Is the unit capable of flight?");
    type.Field<bool>("CirclingDirChange",offsetof(T,mCirclingDirChange),
        "Whether unit should ever change flight direction while circling");
    type.Field<bool>("CirclingOrientTowardsTarget",offsetof(T,mCirclingOrientTowardsTarget),
        "While circling target, should we orient towards target?");
    type.Field<bool>("FlyInWater",offsetof(T,mFlyInWater),
        "Can this unit fly under water?");
    type.Field<bool>("HoverOverAttack",offsetof(T,mHoverOverAttack),
        "Whether unit should hover over the target directly to attack... used for cases like the C.Z.A.R");
    type.Field<bool>("Winged",offsetof(T,mWinged),
        "Does the unit use wings for forward flight?");
    type.Field<float>("AutoLandTime",offsetof(T,mAutoLandTime),
        "Timer to automatically initate landing on ground if idle");
    type.Field<float>("BankFactor",offsetof(T,mBankFactor),
        "How much aircraft banks in turns; negative to lean out");
    type.Field<float>("BreakOffTrigger",offsetof(T,mBreakOffTrigger),
        "Distance to target to trigger the breaking off attack");
    type.Field<float>("BreakOffDistance",offsetof(T,mBreakOffDistance),
        "Distnace to break off before turning around for another attack run");
    type.Field<float>("BombDropThreshold",offsetof(T,mBombDropThreshold),
        "Threshold to release point before releasing ordinance?");
    type.Field<float>("CirclingAirSpeed",offsetof(T,mCirclingAirSpeed),
        "Air speed while circling");
    type.Field<float>("CirclingElevationChangeRatio",offsetof(T,mCirclingElevationChangeRatio),
        "Elevation change ratio of unit when circling");
    type.Field<float>("CirclingFlightChangeFrequency",offsetof(T,mCirclingFlightChangeFrequency),
        "Frequency of flight pattern change for unit");
    type.Field<float>("CirclingRadiusChangeMaxRatio",offsetof(T,mCirclingRadiusChangeMaxRatio),
        "Max circling radius ratio for unit");
    type.Field<float>("CirclingRadiusChangeMinRatio",offsetof(T,mCirclingRadiusChangeMinRatio),
        "Min circling radius ratio for unit");
    type.Field<float>("CirclingRadiusVsAirMult",offsetof(T,mCirclingRadiusVsAirMult),
        "Multiplier to the circling radius when targetting another air unit");
    type.Field<float>("CirclingTurnMult",offsetof(T,mCirclingTurnMult),
        "Adjust turning ability when in circling mode");
    type.Field<float>("CombatTurnSpeed",offsetof(T,mCombatTurnSpeed),
        "Maximum combat turn speed of the unit for special manuvers");
    type.Field<float>("EngageDistance",offsetof(T,mEngageDistance),
        "Distance to being engaging enemy target in attack task");
    type.Field<float>("KMove",offsetof(T,mKMove),
        "Controller proportional parameter for horizontal motion");
    type.Field<float>("KMoveDamping",offsetof(T,mKMoveDamping),
        "Controller damping parameter for horizontal motion");
    type.Field<float>("KLift",offsetof(T,mKLift),
        "Controller proportional parameter for vertical motion");
    type.Field<float>("KLiftDamping",offsetof(T,mKLiftDamping),
        "Controller damping parameter for vertical motion");
    type.Field<float>("KTurn",offsetof(T,mKTurn),
        "Controller proportional parameter for heading changes");
    type.Field<float>("KTurnDamping",offsetof(T,mKTurnDamping),
        "Controller damping parameter for heading changes");
    type.Field<float>("KRoll",offsetof(T,mKRoll),
        "Controller proportional parameter for roll changes");
    type.Field<float>("KRollDamping",offsetof(T,mKRollDamping),
        "Controller damping parameter for roll changes");
    type.Field<float>("MaxAirspeed",offsetof(T,mMaxAirspeed),
        "Maximum airspeed");
    type.Field<float>("MinAirspeed",offsetof(T,mMinAirspeed),
        "Minimum combat airspeed");
    type.Field<float>("LiftFactor",offsetof(T,mLiftFactor),
        "How much altitude the unit can gain/loose per second");
    type.Field<float>("PredictAheadForBombDrop",offsetof(T,mPredictAheadForBombDrop),
        "Time to predict ahead for moving targets?");
    type.Field<float>("RandomBreakOffDistanceMult",offsetof(T,mRandomBreakOffDistanceMult),
        "Random multiplier applied to the break off distance for winged aircrafts");
    type.Field<float>("RandomMinChangeCombatStateTime",offsetof(T,mRandomMinChangeCombatStateTime),
        "Random min time to switch combat state in seconds for winged aircrafts");
    type.Field<float>("RandomMaxChangeCombatStateTime",offsetof(T,mRandomMaxChangeCombatStateTime),
        "Random max time to switch combat state in seconds for winged aircrafts");
    type.Field<float>("StartTurnDistance",offsetof(T,mStartTurnDistance),
        "Distance from target at which to start turning to align with it");
    type.Field<float>("SustainedTurnThreshold",offsetof(T,mSustainedTurnThreshold),
        "Length of time allowed for sustained turn before we re-try a different approach");
    type.Field<float>("TightTurnMultiplier",offsetof(T,mTightTurnMultiplier),
        "Additional turning multiplier ability during a tight turn manuver");
    type.Field<float>("TransportHoverHeight",offsetof(T,mTransportHoverHeight),
        "This transport will stay at this height when picking up and dropping off units");
    type.Field<float>("TurnSpeed",offsetof(T,mTurnSpeed),
        "Regular turn speed of the unit");
}

void TransportBonesFields(BlueprintType<RUnitBlueprintTransportBones>& type) {
    using T=RUnitBlueprintTransportBones;
    type.Field<std::string>("TransportType",offsetof(T,mTransportType),
        "They type of units to attach to these bones");
    type.Field<std::vector<std::string>>("Bones",offsetof(T,mBones),
        "List of bones that can have units attached to them");
}

void TransportFields(BlueprintType<RUnitBlueprintTransport>& type) {
    using T=RUnitBlueprintTransport;
    type.Field<float>("StorageRange",offsetof(T,mStorageRange),
        "The range the unit can attach units into storage from. Defaults to -1 or use Default move.");
    type.Field<float>("TeleportTime",offsetof(T,mTeleportTime),
        "Time it takes for a unit to use teleporter; Negative values mean do not use - defaults to -1.f");
    type.Field<int>("StorageSize",offsetof(T,mStorageSize),
        "How many storage slots this unit takes inside a carrier/transport");
    type.Field<int>("StorageSlots",offsetof(T,mStorageSlots),
        "How many internal storage slots available for the transport on top of the attach points");
    type.Field<bool>("AirClass",offsetof(T,mAirClass),
        "These define that the unit can only land on air staging platforms");
    type.Field<bool>("MoveToPickupUnits",offsetof(T,mMoveToPickupUnits),
        "These define that the unit can only land on air staging platforms");
    type.Field<std::string>("AttachType",offsetof(T,mAttachType),
        "The type of transport this unit will attach to");
    type.Field<std::string>("AttachBone",offsetof(T,mAttachBone),
        "The bone used to attach to a transport with");
    type.Field<std::vector<std::string>>("LandingBones",offsetof(T,mLandingBones),
        "Names of the bones used for things to land");
    type.Field<std::vector<std::string>>("LaunchingBones",offsetof(T,mLaunchingBones),
        "names of the bones we use to launch units");
    type.Field<std::vector<RUnitBlueprintTransportBones>>("TransportBoneSets",offsetof(T,mTransportBoneSets),
        "The data for what bones a transport has that allow for units to attach to it");
}

void NavigationFields(BlueprintType<RUnitBlueprintNavigation>& type) {
    using T=RUnitBlueprintNavigation;
    type.Field<float>("GroundFriction",offsetof(T,mGroundFriction),
        "unit friction on default ground type");
    type.Field<float>("MaxRepulseForce",offsetof(T,mMaxRepulseForce),
        "Max force used to keep away from obstacles (scales exponentially as object gets closer within range)");
    type.Field<float>("Radius",offsetof(T,mRadius),
        "Radius used for detecting other obstacles");
    type.Field<float>("RepulseRange",offsetof(T,mRepulseRange),
        "Range used for obstacle avoidance  (beyond detection radius)");
    type.Field<float>("PathGoalRadius",offsetof(T,mPathGoalRadius),
        "Radius from goal unit should get within");
    type.Field<ERuleBPUnitCostFieldSize>("CostFieldCategory",offsetof(T,mCostFieldCategory),
        "Cost field category (Small, Medium, or Large)");
    type.Field<unsigned char>("FootprintSizeX",offsetof(T,mFootprintSizeX),
        "Navigation footprint size in X direction");
    type.Field<unsigned char>("FootprintSizeZ",offsetof(T,mFootprintSizeZ),
        "Navigation footprint size in Z direction");
    type.Field<bool>("DisableOnKilled",offsetof(T,mDisableOnKilled),
        "Destroy nav agent when owner unit is killed (as opposed to when unit is destroyed)");
    type.Field<bool>("IgnoreNeighbors",offsetof(T,mIgnoreNeighbors),
        "ignore neighbors will set the nav agent to not even try to steer around neighbors when steering/pathing.");
    type.Field<std::vector<unsigned char>>("CostStamp",offsetof(T,mCostStamp),
        "CostStamp for navigation, length == width x height ( used by buildings )");
}

void AIAttackerFields(BlueprintType<RUnitBlueprintAIAttacker>& type) {
    using T=RUnitBlueprintAIAttacker;
    type.Field<float>("AttackAlertMaxWait",offsetof(T,mAttackAlertMaxWait),
        "The maximum amount of time a unit will wait to attack after being alerted to an enemy.");
    type.Field<float>("AttackAlertMinWait",offsetof(T,mAttackAlertMinWait),
        "The minimum amount of time a unit will wait to attack after being alerted to an enemy.");
    type.Field<float>("AttackAlertRadius",offsetof(T,mAttackAlertRadius),
        "The radius that a unit will alert allies around himself of an enemy.");
    type.Field<float>("AttackAngle",offsetof(T,mAttackAngle),
        "Desired angle to face target to maximize the number of guns able to hit the targets");
    type.Field<float>("AttackScanRadius",offsetof(T,mAttackScanRadius),
        "Range within which we'll try to attack enemies when not doing something else");
    type.Field<float>("AttackReturnRadius",offsetof(T,mAttackReturnRadius),
        "Range at which we give up attacking and return to our last recorded location");
    type.Field<EFireState>("InitialFireState",offsetof(T,mInitialFireState),
        "Initial fire state of the unit. Return fire, attack ground, hold fire.");
    type.Field<bool>("AutoSurfaceToAttack",offsetof(T,mAutoSurfaceToAttack),
        "Automatically surface to attack ground targets");
    type.Field<bool>("NeedUnpack",offsetof(T,mNeedUnpack),
        "Unit should unpack before firing weapon");
    type.Field<bool>("RelocateToFire",offsetof(T,mRelocateToFire),
        "Relocate to fire if there is no valid firing trajectory for it's current target.");
    type.Field<bool>("RequireFiringTrajectory",offsetof(T,mRequireFiringTrajectory),
        "When choosing a target to fire on, test firing trajectory to insure that this target is a good pick.");
    type.Field<bool>("IgnoreAlliances",offsetof(T,mIgnoreAlliances),
        "Sets whether this unit can attack allies or not.");
    type.Field<std::string>("PrimaryWeapon",offsetof(T,mPrimaryWeapon),
        "Primary weapon that the unit's attacker uses for AI behavior determination");
}

void AIFields(BlueprintType<RUnitBlueprintAI>& type) {
    using T=RUnitBlueprintAI;
    type.Field<RUnitBlueprintAIAttacker>("Attacker",offsetof(T,mAttacker),
        "Air control information for the unit");
    type.Field<float>("BeaconRange",offsetof(T,mBeaconRange),
        "Thie is the range at which we can set a beacon");
    type.Field<float>("EscortDefendRadius",offsetof(T,mEscortDefendRadius),
        "Range within which to defend an escorted unit.");
    type.Field<float>("EscortFollowRadius",offsetof(T,mEscortFollowRadius),
        "Range within which we consider ourselves good escorts when not doing something else");
    type.Field<float>("EscortInterruptRadius",offsetof(T,mEscortInterruptRadius),
        "Range at which we give up attacking or doing other things to resume escorting");
    type.Field<float>("GuardReturnRadius",offsetof(T,mGuardReturnRadius),
        "Maximum range from the guarded unit before initiating return");
    type.Field<float>("GuardScanRadius",offsetof(T,mGuardScanRadius),
        "Guard range for the unit");
    type.Field<float>("RefuelingMultiplier",offsetof(T,mRefuelingMultiplier),
        "This multiplier is applied when a staging platform is refueling an air unit");
    type.Field<float>("RefuelingRepairAmount",offsetof(T,mRefuelingRepairAmount),
        "This amount of repair per second offered to refueling air units");
    type.Field<float>("RepairConsumeEnergy",offsetof(T,mRepairConsumeEnergy),
        "This amount of energy per second required to repair air unit");
    type.Field<float>("RepairConsumeMass",offsetof(T,mRepairConsumeMass),
        "This amount of mass per second require to repair air unit");
    type.Field<float>("StagingPlatformScanRadius",offsetof(T,mStagingPlatformScanRadius),
        "Range for staging platforms to look for planes to repair and refuel when they are on patrol");
    type.Field<float>("WanderMinRadius",offsetof(T,mWanderMinRadius),
        "The minimum distance a unit is allowed to wander from their starting position.");
    type.Field<float>("WanderMaxRadius",offsetof(T,mWanderMaxRadius),
        "The maximum distance a unit is allowed to wander from their starting position.");
    type.Field<float>("WanderMinWaitTime",offsetof(T,mWanderMinWaitTime),
        "The minimum amount of time a unit will idle before starting to wander again.");
    type.Field<float>("WanderMaxWaitTime",offsetof(T,mWanderMaxWaitTime),
        "The maximum amount of time a unit will idle before starting to wander again.");
    type.Field<bool>("ShowAssistRangeOnSelect",offsetof(T,mShowAssistRangeOnSelect),
        "Show assist range for the unit if selected");
    type.Field<bool>("RepairBeforeAttack",offsetof(T,mRepairBeforeAttack),
        "Whether the unit favors repairing first or attacking.");
    type.Field<std::string>("BeaconName",offsetof(T,mBeaconName),
        "Thie is the beacon that this unit will create under some circumstances");
    type.Field<std::string>("GuardFormationName",offsetof(T,mGuardFormationName),
        "The formation name used for guarding this unit");
    type.Field<std::vector<std::string>>("TargetBones",offsetof(T,mTargetBones),
        "Some target bones setup for other units to aim at instead of the default center pos");
}

void BuildArmManipulatorFields(BlueprintType<RUnitBlueprintBuildArmManipulator>& type) {
    using T=RUnitBlueprintBuildArmManipulator;
    type.Field<float>("PitchSlew",offsetof(T,mPitchSlew),
        "Rate that the manipulator pitch, slew's towards it's aim location");
    type.Field<float>("YawSlew",offsetof(T,mYawSlew),
        "Rate that the manipulator yaw, slew's towards it's aim location");
    type.Field<std::string>("AimBone",offsetof(T,mAimBone),
        "Build arm manipulator aim bone");
    type.Field<std::string>("PitchBone",offsetof(T,mPitchBone),
        "Build arm manipulator pitch bone");
    type.Field<std::string>("YawBone",offsetof(T,mYawBone),
        "Build arm manipulator yaw bone");
    type.Field<bool>("AutoInitiateRepairCommand",offsetof(T,mAutoInitiateRepairCommand),
        "Flag to specify if the unit will initate an repair command when idle if an friendly target comes within tracking range.");
}

void BuildFields(BlueprintType<RUnitBlueprintBuild>& type) {
    using T=RUnitBlueprintBuild;
    type.Field<float>("AssistMultiplier",offsetof(T,mAssistMultiplier),
        "Multiplier against the build rate of assisting a unit or structure.");
    type.Field<float>("FinishBuildAnimDelay",offsetof(T,mFinishBuildAnimDelay),
        "Rolloff animation time that is factored into the unit finishing early. Used by factories.");
    type.Field<float>("FinishBuildRolloffDelay",offsetof(T,mFinishBuildRolloffDelay),
        "Time after a unit is done building and rolloff/unpack animation, that we wait before playing the repack animation. Used by factories.");
    type.Field<float>("MaxRepairDistance",offsetof(T,mMaxRepairDistance),
        "Maximum range the unit must be tp the target must be within this range before the unit can perform operation");
    type.Field<float>("RepairScanRadius",offsetof(T,mRepairScanRadius),
        "Max scan distance to find a valid repair target.");
    type.Field<float>("RepairTargetCheckInterval",offsetof(T,mRepairTargetCheckInterval),
        "Interval between checks for a new repair target. Default is three seconds");
    type.Field<std::vector<RUnitBlueprintBuildArmManipulator>>("BuildArmManipulators",offsetof(T,mBuildArmManipulators),
        "List of build arm manipulators");
    type.Field<std::vector<std::string>>("BuildModifiersExclusionCategory",offsetof(T,mBuildModifiersExclusionCategory),
        "List of unit categories that are excluded from this units' build rate/cost/time reduction modifiers.");
    type.Field<bool>("BuildClearsCommandQueue",offsetof(T,mBuildClearsCommandQueue),
        "New build orders will clear the command queue, rather than appending to the queue that occurs by default");
    type.Field<bool>("BuildSingle",offsetof(T,mBuildSingle),
        "Unit can only build one unit at a time.");
}

void DefenseShieldFields(BlueprintType<RUnitBlueprintDefenseShield>& type) {
    using T=RUnitBlueprintDefenseShield;
    type.Field<float>("ShieldSize",offsetof(T,mShieldSize),
        "Shield diameter");
    type.Field<float>("RegenAssistMult",offsetof(T,mRegenAssistMult),
        "Regen assist multiplier");
}

void DefenseFields(BlueprintType<RUnitBlueprintDefense>& type) {
    using T=RUnitBlueprintDefense;
    type.Field<int>("AirThreatLevel",offsetof(T,mAirThreatLevel),
        "Amount of threat this poses to the enemy air units");
    type.Field<float>("DamageReductionMultiplier",offsetof(T,mDamageReductionMultiplier),
        "Percentage multiplier against the amount of damage that a unit takes");
    type.Field<int>("EconomyThreatLevel",offsetof(T,mEconomyThreatLevel),
        "Amount of threat this poses to the enemy air units");
    type.Field<float>("Health",offsetof(T,mHealth),
        "Starting health value for the unit");
    type.Field<float>("MaxHealth",offsetof(T,mMaxHealth),
        "Max health value for the unit");
    type.Field<float>("RegenRate",offsetof(T,mRegenRate),
        "Amount of health to regenerate per second");
    type.Field<float>("RepairRegenRate",offsetof(T,mRepairRegenRate),
        "While repaired, amount of health to regenerate per second");
    type.Field<int>("SurfaceThreatLevel",offsetof(T,mSurfaceThreatLevel),
        "Amount of threat this poses to the enemy air units");
    type.Field<RUnitBlueprintDefenseShield>("Shield",offsetof(T,mShield),
        "Shield information");
    type.Field<std::string>("ArmorType",offsetof(T,mArmorType),
        "The Armor type name");
}

void IntelFields(BlueprintType<RUnitBlueprintIntel>& type) {
    using T=RUnitBlueprintIntel;
    type.Field<unsigned>("RadarRadius",offsetof(T,mRadarRadius),
        "How far our radar coverage goes");
    type.Field<unsigned>("SonarRadius",offsetof(T,mSonarRadius),
        "How far our radar coverage goes");
    type.Field<unsigned>("OmniRadius",offsetof(T,mOmniRadius),
        "How far our radar coverage goes");
    type.Field<unsigned>("VisionRadius",offsetof(T,mVisionRadius),
        "How far we can see above water");
    type.Field<unsigned>("WaterVisionRadius",offsetof(T,mWaterVisionRadius),
        "How far we can see underwater");
    type.Field<bool>("RadarStealth",offsetof(T,mRadarStealth),
        "Single unit radar stealth");
    type.Field<bool>("SonarStealth",offsetof(T,mSonarStealth),
        "Single unit sonar stealth");
    type.Field<bool>("Cloak",offsetof(T,mCloak),
        "Single unit cloaking");
    type.Field<bool>("ShowIntelOnSelect",offsetof(T,mShowIntelOnSelect),
        "Show intel radius of unit if selected");
    type.Field<unsigned>("RadarStealthFieldRadius",offsetof(T,mRadarStealthFieldRadius),
        "How far our radar stealth goes");
    type.Field<unsigned>("SonarStealthFieldRadius",offsetof(T,mSonarStealthFieldRadius),
        "How far our sonar stealth goes");
    type.Field<unsigned>("CloakFieldRadius",offsetof(T,mCloakFieldRadius),
        "How far our cloaking goes");
    type.Field<SMinMax<unsigned>>("JamRadius",offsetof(T,mJamRadius),
        "How far we create fake blips");
    type.Field<unsigned char>("JammerBlips",offsetof(T,mJammerBlips),
        "How many blips does a jammer produce?");
    type.Field<SMinMax<unsigned>>("SpoofRadius",offsetof(T,mSpoofRadius),
        "How far off to displace blip");
}

void EconomyFields(BlueprintType<RUnitBlueprintEconomy>& type) {
    using T=RUnitBlueprintEconomy;
    type.Field<float>("BuildEnergyCostMultiplier",offsetof(T,mBuildEnergyCostMultiplier),
        "Multiplier against the energy cost of a built unit, that reduces the builders cost to build it.");
    type.Field<float>("BuildMassCostMultiplier",offsetof(T,mBuildMassCostMultiplier),
        "Multiplier against the mass cost of a built unit, that reduces the builders cost to build it.");
    type.Field<float>("BuildRate",offsetof(T,mBuildRate),
        "How efficient a unit is at building");
    type.Field<float>("BuildTime",offsetof(T,mBuildTime),
        "How long it takes to build this unit (in seconds)");
    type.Field<float>("BuildTimeMultiplier",offsetof(T,mBuildTimeMultiplier),
        "Multiplier that reduces the time of a builder unit to build another unit");
    type.Field<float>("CaptureRate",offsetof(T,mCaptureRate),
        "How efficient a unit is at capturing");
    type.Field<float>("CaptureTimeMult",offsetof(T,mCaptureTimeMult),
        "How long it takes to capture this unit (multiplier of build time)");
    type.Field<float>("InitialRallyX",offsetof(T,mInitialRallyX),
        "default rally point Xfor the factory");
    type.Field<float>("InitialRallyZ",offsetof(T,mInitialRallyZ),
        "default rally point Z for the factory");
    type.Field<float>("SacrificeCaptureTimeMult",offsetof(T,mSacrificeCaptureTimeMult),
        "How long it takes to capture this unit using sacrifice capture (mult of build time)");
    type.Field<float>("EnergyValue",offsetof(T,mEnergyValue),
        "Energy value this unit. Base energy value to build this unit, and the base reclaim value.");
    type.Field<float>("MassValue",offsetof(T,mMassValue),
        "Mass value this unit. Base mass value to build this unit, and the base reclaim value.");
    type.Field<float>("MaxBuildDistance",offsetof(T,mMaxBuildDistance),
        "Maximum build range of the unit. The target must be within this range before the builder can perform operation");
    type.Field<float>("MaxCaptureDistance",offsetof(T,mMaxCaptureDistance),
        "Maximum capture range of the unit. The target must be within this range before the unit can capture.");
    type.Field<float>("ProductionPerSecondEnergy",offsetof(T,mProductionPerSecondEnergy),
        "Produces this much energy per second");
    type.Field<float>("ProductionPerSecondMass",offsetof(T,mProductionPerSecondMass),
        "Produces this much mass per second");
    type.Field<float>("ProductionPerSecondResearch",offsetof(T,mProductionPerSecondResearch),
        "Produces this much research per second");
    type.Field<float>("ReclaimRate",offsetof(T,mReclaimRate),
        "How efficient a unit is at reclaiming");
    type.Field<float>("RepairRate",offsetof(T,mRepairRate),
        "How efficient a unit is at repairing");
    type.Field<float>("StorageEnergy",offsetof(T,mStorageEnergy),
        "Energy storage capacity provided by this unit");
    type.Field<float>("StorageMass",offsetof(T,mStorageMass),
        "Mass storage capacity provided by this unit");
    type.Field<int>("BuildUnit1Count",offsetof(T,mBuildUnit1Count),
        "DRRTS: Number of unit 1 that I can build at a time");
    type.Field<int>("BuildUnit2Count",offsetof(T,mBuildUnit2Count),
        "DRRTS: Number of unit 2 that I can build at a time");
    type.Field<bool>("NaturalProducer",offsetof(T,mNaturalProducer),
        "Produces resource naturally and does not consume anything");
    type.Field<bool>("NeedToFaceTargetToBuild",offsetof(T,mNeedToFaceTargetToBuild),
        "builder needs to face target before it can build/repair");
    type.Field<std::vector<std::string>>("BuildableCategory",offsetof(T,mBuildableCategory),
        "One of the unit categories that can be built by this unit");
    type.Field<std::vector<std::string>>("RebuildBonusIds",offsetof(T,mRebuildBonusIds),
        "You will get bonus if you rebuild this unit over the wreckage of these wreckages");
    type.Field<std::string>("BuildUnit1",offsetof(T,mBuildUnit1),
        "DRRTS: Unit id of the first unit I'm allowed to build");
    type.Field<std::string>("BuildUnit2",offsetof(T,mBuildUnit2),
        "DRRTS: Unit id of the second unit I'm allowed to build");
}

void CostumeFields(BlueprintType<RUnitBlueprintCostume>& type) {
    using T=RUnitBlueprintCostume;
    type.Field<bool>("Enabled",offsetof(T,mEnabled),
        "If costuming is enabled for this unit");
    type.Field<std::vector<std::string>>("DefaultSets",offsetof(T,mDefaultSets),
        "Default costume sets to apply to unit");
    type.Field<std::vector<std::string>>("RequiredCostumeCategories",offsetof(T,mRequiredCostumeCategories),
        "Required costume categories for unit to be in");
}

void UpgradeInfoFields(BlueprintType<RUnitBlueprintUpgradeInfo>& type) {
    using T=RUnitBlueprintUpgradeInfo;
    type.Field<ERuleBPUnitUpgradeType>("ERUpgrade",offsetof(T,mERUpgrade),
        "The type of upgrade of the block");
    type.Field<bool>("Enabled",offsetof(T,mEnabled),
        "When we have multiple upgrades to choose from only one can be picked");
    type.Field<std::vector<std::string>>("UpgradeUnits",offsetof(T,mUpgradeUnits),
        "The name of the units that contains the upgrade");
}

void VendorFields(BlueprintType<RUnitBlueprintVendor>& type) {
    using T=RUnitBlueprintVendor;
    type.Field<int>("OpenRange",offsetof(T,mOpenRange),
        "Range at which vendor can be opened");
    type.Field<bool>("AutoVend",offsetof(T,mAutoVend),
        "Automatically vend all items when activated");
    type.Field<bool>("KillWhenUsed",offsetof(T,mKillWhenUsed),
        "Range at which vendor can be opened");
    type.Field<std::string>("VendorName",offsetof(T,mVendorName),
        "Name of vendor blueprint used by this unit");
}

void AbilityInfoFields(BlueprintType<RUnitBlueprintAbilityInfo>& type) {
    using T=RUnitBlueprintAbilityInfo;
    type.Field<std::string>("Blueprint",offsetof(T,mBlueprint),
        "Ability blueprint to use");
    type.Field<std::string>("Slot",offsetof(T,mSlot),
        "Slot to bind this ability to");
}

void UnitFields(BlueprintType<RUnitBlueprint>& type) {
    using T=RUnitBlueprint;
    type.Base<REntityBlueprint>();
    type.Field<RAnimTreeBlueprint>("AnimTree",offsetof(T,mAnimTree),
        "AnimTree for animation management for the unit");
    type.Field<RUnitBlueprintAI>("AI",offsetof(T,mAI),
        "AI information for the unit");
    type.Field<RUnitBlueprintAir>("Air",offsetof(T,mAir),
        "Air control information for the unit");
    type.Field<RUnitBlueprintBuild>("Build",offsetof(T,mBuild),
        "Build information for the unit");
    type.Field<RUnitBlueprintCostume>("Costume",offsetof(T,mCostume),
        "Costume information for the unit");
    type.Field<RUnitBlueprintDefense>("Defense",offsetof(T,mDefense),
        "Defense information for the unit");
    type.Field<RUnitBlueprintDisplay>("Display",offsetof(T,mDisplay),
        "Display information for the unit");
    type.Field<RUnitBlueprintEconomy>("Economy",offsetof(T,mEconomy),
        "Economy information for the unit");
    type.Field<RUnitBlueprintGeneral>("General",offsetof(T,mGeneral),
        "General information for the unit");
    type.Field<RUnitBlueprintIntel>("Intel",offsetof(T,mIntel),
        "Intel information for the unit");
    type.Field<RUnitBlueprintPhysics>("Physics",offsetof(T,mPhysics),
        "Physics information for the unit");
    type.Field<RUnitBlueprintTransport>("Transport",offsetof(T,mTransport),
        "Transport related information for the unit");
    type.Field<RUnitBlueprintNavigation>("Navigation",offsetof(T,mNavigation),
        "Navigation/Steering information for the unit");
    type.Field<RUnitBlueprintVendor>("Vendor",offsetof(T,mVendor),
        "Vendor information for the unit");
    type.Field<std::vector<RUnitBlueprintAbilityInfo>>("Abilities",offsetof(T,mAbilities),
        "Custom command action information for the unit");
    type.Field<std::vector<RResId>>("Weapons",offsetof(T,mWeapons),
        "Weapon information for the unit");
    type.Field<std::vector<RUnitBlueprintUpgradeInfo>>("Upgrades",offsetof(T,mUpgrades),
        "Upgrades for the unit");
}
#pragma clang diagnostic pop
} // namespace

void UNIT_RegisterBlueprintReflection() {
    ENTITY_RegisterBlueprintReflection();
    ANIMTREE_RegisterReflection();
    SIM_RegisterEnums();
    UNIT_RegisterEnums();
    MINMAX_RegisterReflection();
    gpg::RTYPE_RegisterVector<unsigned char>(
        ".?AV?$vector@EV?$allocator@E@std@@@std@@");
    gpg::RTYPE_RegisterVector<RResId>(
        ".?AV?$vector@VRResId@Moho@@V?$allocator@VRResId@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<float>(
        ".?AV?$vector@MV?$allocator@M@std@@@std@@");
    gpg::RTYPE_RegisterVector<RUnitBlueprintTransportBones>(
        ".?AV?$vector@VRUnitBlueprintTransportBones@Moho@@V?$allocator@VRUnitBlueprintTransportBones@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RUnitBlueprintBuildArmManipulator>(
        ".?AV?$vector@VRUnitBlueprintBuildArmManipulator@Moho@@V?$allocator@VRUnitBlueprintBuildArmManipulator@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RUnitBlueprintUpgradeInfo>(
        ".?AV?$vector@VRUnitBlueprintUpgradeInfo@Moho@@V?$allocator@VRUnitBlueprintUpgradeInfo@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RUnitBlueprintAbilityInfo>(
        ".?AV?$vector@VRUnitBlueprintAbilityInfo@Moho@@V?$allocator@VRUnitBlueprintAbilityInfo@Moho@@@std@@@std@@");
    static BlueprintType<RUnitBlueprintGeneral> general(
        "RUnitBlueprintGeneral",".?AVRUnitBlueprintGeneral@Moho@@",GeneralFields);
    static BlueprintType<RUnitBlueprintDisplay> display(
        "RUnitBlueprintDisplay",".?AVRUnitBlueprintDisplay@Moho@@",DisplayFields);
    static BlueprintType<RUnitBlueprintPhysics> physics(
        "RUnitBlueprintPhysics",".?AVRUnitBlueprintPhysics@Moho@@",PhysicsFields);
    static BlueprintType<RUnitBlueprintAir> air(
        "RUnitBlueprintAir",".?AVRUnitBlueprintAir@Moho@@",AirFields);
    static BlueprintType<RUnitBlueprintTransportBones> transportBones(
        "RUnitBlueprintTransportBones",".?AVRUnitBlueprintTransportBones@Moho@@",TransportBonesFields);
    static BlueprintType<RUnitBlueprintTransport> transport(
        "RUnitBlueprintTransport",".?AVRUnitBlueprintTransport@Moho@@",TransportFields);
    static BlueprintType<RUnitBlueprintNavigation> navigation(
        "RUnitBlueprintNavigation",".?AVRUnitBlueprintNavigation@Moho@@",NavigationFields);
    static BlueprintType<RUnitBlueprintAIAttacker> aiAttacker(
        "RUnitBlueprintAIAttacker",".?AVRUnitBlueprintAIAttacker@Moho@@",AIAttackerFields);
    static BlueprintType<RUnitBlueprintAI> ai(
        "RUnitBlueprintAI",".?AVRUnitBlueprintAI@Moho@@",AIFields);
    static BlueprintType<RUnitBlueprintBuildArmManipulator> buildArmManipulator(
        "RUnitBlueprintBuildArmManipulator",".?AVRUnitBlueprintBuildArmManipulator@Moho@@",BuildArmManipulatorFields);
    static BlueprintType<RUnitBlueprintBuild> build(
        "RUnitBlueprintBuild",".?AVRUnitBlueprintBuild@Moho@@",BuildFields);
    static BlueprintType<RUnitBlueprintDefenseShield> defenseShield(
        "RUnitBlueprintDefenseShield",".?AVRUnitBlueprintDefenseShield@Moho@@",DefenseShieldFields);
    static BlueprintType<RUnitBlueprintDefense> defense(
        "RUnitBlueprintDefense",".?AVRUnitBlueprintDefense@Moho@@",DefenseFields);
    static BlueprintType<RUnitBlueprintIntel> intel(
        "RUnitBlueprintIntel",".?AVRUnitBlueprintIntel@Moho@@",IntelFields);
    static BlueprintType<RUnitBlueprintEconomy> economy(
        "RUnitBlueprintEconomy",".?AVRUnitBlueprintEconomy@Moho@@",EconomyFields);
    static BlueprintType<RUnitBlueprintCostume> costume(
        "RUnitBlueprintCostume",".?AVRUnitBlueprintCostume@Moho@@",CostumeFields);
    static BlueprintType<RUnitBlueprintUpgradeInfo> upgradeInfo(
        "RUnitBlueprintUpgradeInfo",".?AVRUnitBlueprintUpgradeInfo@Moho@@",UpgradeInfoFields);
    static BlueprintType<RUnitBlueprintVendor> vendor(
        "RUnitBlueprintVendor",".?AVRUnitBlueprintVendor@Moho@@",VendorFields);
    static BlueprintType<RUnitBlueprintAbilityInfo> abilityInfo(
        "RUnitBlueprintAbilityInfo",".?AVRUnitBlueprintAbilityInfo@Moho@@",AbilityInfoFields);
    static BlueprintType<RUnitBlueprint> unit(
        "RUnitBlueprint",".?AVRUnitBlueprint@Moho@@",UnitFields);
    RegisterBlueprintArchive<RUnitBlueprint,&RRuleGameRules::FindUnit>();
}
} // namespace Moho
