#include "ProjectileBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "DrawMath.h"
#include "SharedRandom.h"
#include "SimPrecision.h"
#include "PrefetchSet.h"

namespace Moho {
namespace {
void ProjectileDefenseFields(BlueprintType<RProjectileBlueprintDefense>& type) {
    using T=RProjectileBlueprintDefense;
    type.Field<float>("Health",offsetof(T,mHealth),
        "Projectile health value");
    type.Field<float>("MaxHealth",offsetof(T,mMaxHealth),
        "Projectile max health value");
}

void ProjectileDisplayFields(BlueprintType<RProjectileBlueprintDisplay>& type) {
    using T=RProjectileBlueprintDisplay;
    type.Field<RResId>("MeshBlueprint",offsetof(T,mMeshBlueprint),
        "Mesh to use as the display of this projectile");
    type.Field<float>("UniformScale",offsetof(T,mUniformScale),
        "Uniform scale to apply to mesh");
    type.Field<float>("MeshScaleRange",offsetof(T,mMeshScaleRange),
        "range uniform scale of this projectile");
    type.Field<float>("MeshScaleVelocity",offsetof(T,mMeshScaleVelocity),
        "rate at which scale changes");
    type.Field<float>("MeshScaleVelocityRange",offsetof(T,mMeshScaleVelocityRange),
        "range rate at which scale changes");
    type.Field<bool>("CameraFollowsProjectile",offsetof(T,mCameraFollowsProjectile),
        "Set if tracking camera should follow this projectile when it's created.");
    type.Field<float>("CameraFollowTimeout",offsetof(T,mCameraFollowTimeout),
        "After I die, how long until we snap the camera back to the launcher?");
    type.Field<float>("StrategicIconSize",offsetof(T,mStrategicIconSize),
        "How large is the strategic icon square for the projectile");
    type.Field<bool>("StrategicIconIgnoreIntel",offsetof(T,mStrategicIconIgnoreIntel),
        "Does the strategic icon for this projectile ignore the intel grid and always render for all players?");
}

void ProjectilePhysicsFields(BlueprintType<RProjectileBlueprintPhysics>& type) {
    using T=RProjectileBlueprintPhysics;
    type.Field<float>("Acceleration",offsetof(T,mAcceleration),
        "Forward acceleration of the Projectile.");
    type.Field<float>("AccelerationRange",offsetof(T,mAccelerationRange),
        "Random variation around Acceleration.");
    type.Field<bool>("CollideEntity",offsetof(T,mCollideEntity),
        "Whether to check the projectile for collisions against other entities.");
    type.Field<bool>("CollideProjectile",offsetof(T,mCollideProjectile),
        "Whether to check the projectile for collisions against other projectiles.");
    type.Field<bool>("CollideSurface",offsetof(T,mCollideSurface),
        "Whether to check the projectile for collisions against terrain/water.");
    type.Field<float>("DetonateAboveHeight",offsetof(T,mDetonateAboveHeight),
        "Projectile will detonate when going above this height above ground.");
    type.Field<float>("DetonateBelowHeight",offsetof(T,mDetonateBelowHeight),
        "Projectile will detonate when dipping under this height above ground.");
    type.Field<float>("InitialSpeed",offsetof(T,mInitialSpeed),
        "Initial speed for the projectile.");
    type.Field<float>("InitialSpeedRange",offsetof(T,mInitialSpeedRange),
        "Random variation around InitialSpeed");
    type.Field<bool>("LeadTarget",offsetof(T,mLeadTarget),
        "Whether projectiles should lead their target. Applies only to tracking projectiles.");
    type.Field<float>("Lifetime",offsetof(T,mLifetime),
        "Numbers of seconds I'm alive");
    type.Field<float>("LifetimeRange",offsetof(T,mLifetimeRange),
        "Random variation around Lifetime");
    type.Field<float>("MaxSpeed",offsetof(T,mMaxSpeed),
        "Maximum speed for the Projectile");
    type.Field<float>("MaxSpeedRange",offsetof(T,mMaxSpeedRange),
        "Random variation around MaxSpeed");
    type.Field<bool>("MustHitAssignedTarget",offsetof(T,mMustHitAssignedTarget),
        "True if this projectile will only collide with its tracking target");
    type.Field<bool>("StayUnderwater",offsetof(T,mStayUnderwater),
        "Whether projectiles should try to stay underwater. Applies only to tracking projectiles.");
    type.Field<bool>("StayUpright",offsetof(T,mStayUpright),
        "True if projectile should always remain upright.");
    type.Field<bool>("TrackTarget",offsetof(T,mTrackTarget),
        "True if projectile should turn to track its target.");
    type.Field<bool>("TrackTargetGround",offsetof(T,mTrackTargetGround),
        "True if projectile should turn to track to a fixed ground position.");
    type.Field<float>("TurnRate",offsetof(T,mTurnRate),
        "Max turn rate for the projectile, in degrees per second. Applies only to tracking and velocity-aligned projectiles.");
    type.Field<float>("TurnRateRange",offsetof(T,mTurnRateRange),
        "Random variation around TurnRate.");
    type.Field<bool>("UseGravity",offsetof(T,mUseGravity),
        "True if the projectile is initially affected by gravity.");
    type.Field<bool>("VelocityAlign",offsetof(T,mVelocityAlign),
        "True if projectile should always face the direction its moving.");
    type.Field<float>("PositionX",offsetof(T,mPositionX),
        "Initial Position offset X component");
    type.Field<float>("PositionXRange",offsetof(T,mPositionXRange),
        "Random variation around PositionX");
    type.Field<float>("PositionY",offsetof(T,mPositionY),
        "Initial Position offset Y component");
    type.Field<float>("PositionYRange",offsetof(T,mPositionYRange),
        "Random variation around PositionY");
    type.Field<float>("PositionZ",offsetof(T,mPositionZ),
        "Initial Position offset Z component");
    type.Field<float>("PositionZRange",offsetof(T,mPositionZRange),
        "Random variation around PositionZ");
    type.Field<float>("DirectionX",offsetof(T,mDirectionX),
        "Initial Direction X component");
    type.Field<float>("DirectionXRange",offsetof(T,mDirectionXRange),
        "Random variation around DirectionX");
    type.Field<float>("DirectionY",offsetof(T,mDirectionY),
        "Initial Direction Y component");
    type.Field<float>("DirectionYRange",offsetof(T,mDirectionYRange),
        "Random variation around DirectionY");
    type.Field<float>("DirectionZ",offsetof(T,mDirectionZ),
        "Initial Direction Z component");
    type.Field<float>("DirectionZRange",offsetof(T,mDirectionZRange),
        "Random variation around DirectionZ");
    type.Field<float>("BounceVelDamp",offsetof(T,mBounceVelDamp),
        "Bounce velocity dampening. .75 loses 75% velocity, def: 0.5f");
    type.Field<bool>("DestroyOnWater",offsetof(T,mDestroyOnWater),
        "Destroy this entity if it touches water");
    type.Field<int>("MaxBounceCount",offsetof(T,mMaxBounceCount),
        "Maximum times to bounce on terrain before impact");
    type.Field<int>("MinBounceCount",offsetof(T,mMinBounceCount),
        "Minimum times to bounce on terrain before impact");
    type.Field<float>("RotationalVelocity",offsetof(T,mRotationalVelocity),
        "rotation rate in random direction");
    type.Field<float>("RotationalVelocityRange",offsetof(T,mRotationalVelocityRange),
        "range rotation rate in random direction");
    type.Field<float>("MaxZigZag",offsetof(T,mMaxZigZag),
        "Max amount of zig-zag deflection");
    type.Field<float>("ZigZagFrequency",offsetof(T,mZigZagFrequency),
        "Frequency of zig-zag directional changes in seconds");
    type.Field<bool>("RealisticOrdinance",offsetof(T,mRealisticOrdinance),
        "Realistic free fall ordinance type weapon");
    type.Field<bool>("StraightDownOrdinance",offsetof(T,mStraightDownOrdinance),
        "bombs that always drop stright down");
}

void PropDisplayFields(BlueprintType<RPropBlueprintDisplay>& type) {
    using T=RPropBlueprintDisplay;
    type.Field<RResId>("MeshBlueprint",offsetof(T,mMeshBlueprint),
        "Name of mesh blueprint to use. Leave blank to use default mesh.");
    type.Field<float>("UniformScale",offsetof(T,mUniformScale),
        "Uniform scale to apply to mesh");
}

void PropDefenseFields(BlueprintType<RPropBlueprintDefense>& type) {
    using T=RPropBlueprintDefense;
    type.Field<float>("MaxHealth",offsetof(T,mMaxHealth),
        "Max health value for the prop");
    type.Field<float>("Health",offsetof(T,mHealth),
        "Starting health value for the prop");
}

void PropEconomyFields(BlueprintType<RPropBlueprintEconomy>& type) {
    using T=RPropBlueprintEconomy;
    type.Field<std::string>("AssociatedUnitBP",offsetof(T,mAssociatedUnitBP),
        "Associated unit blueprint id that this prop may have");
    type.Field<float>("EnergyValue",offsetof(T,mEnergyValue),
        "Energy resource value of this prop");
    type.Field<float>("MassValue",offsetof(T,mMassValue),
        "Mass resource value of this prop");
    type.Field<float>("ReclaimTime",offsetof(T,mReclaimTime),
        "Time it takes to reclaim this prop");
}

void PropPhysicsFields(BlueprintType<RPropBlueprintPhysics>& type) {
    using T=RPropBlueprintPhysics;
    type.Field<bool>("BlockPath",offsetof(T,mBlockPath),
        "Does this prop block pathfinding and occupy the nav grid?");
    type.Field<bool>("Destructable",offsetof(T,mDestructable),
        "Does this prop get destroyed by unit collision?");
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void ProjectileFields(BlueprintType<RProjectileBlueprint>& type) {              // 0x579260
    using T=RProjectileBlueprint;
    type.Base<REntityBlueprint>();
    type.Field<std::string>("DevStatus",offsetof(T,mDevStatus),"Development Status");
    type.Field<RProjectileBlueprintDefense>("Defense",offsetof(T,mDefense),"Defense information for the Projectile");
    type.Field<RProjectileBlueprintDisplay>("Display",offsetof(T,mDisplay),"Display information for the Projectile");
    type.Field<RProjectileBlueprintPhysics>("Physics",offsetof(T,mPhysics),"Physics information for the Projectile");
}
void PropFields(BlueprintType<RPropBlueprint>& type) {                          // 0x57ab10
    using T=RPropBlueprint;
    type.Base<REntityBlueprint>();
    type.Field<RPropBlueprintDisplay>("Display",offsetof(T,mDisplay),"Display information for the unit");
    type.Field<RPropBlueprintDefense>("Defense",offsetof(T,mDefense),"Defense information for the unit");
    type.Field<RPropBlueprintEconomy>("Economy",offsetof(T,mEconomy),"Economy information for the unit");
    type.Field<RPropBlueprintPhysics>("Physics",offsetof(T,mPhysics),"Physics information for the unit");
}
#pragma clang diagnostic pop

void ResolveMesh(RResId& mesh,const std::string& source) {
    if (!mesh.mName.empty()) mesh.Assign(ResolveResourcePath(mesh.mName.c_str(),source.c_str()).c_str());
}
double Offset(CMersenneTwister& random,float center,float radius) {
    // The final FADD (e.g. 0x57954c) still uses the caller's precision.
    const auto delta=RandomRange(random,-radius,radius);
    if (SimPrecision::Single()) return RoundRangeValue(static_cast<long double>(delta)+center);
    return delta+center;
}
} // namespace

void PROJECTILE_RegisterReflection() {
    ENTITY_RegisterBlueprintReflection();
    static BlueprintType<RProjectileBlueprintDefense> projectileDefense(
        "RProjectileBlueprintDefense",".?AVRProjectileBlueprintDefense@Moho@@",ProjectileDefenseFields);
    static BlueprintType<RProjectileBlueprintDisplay> projectileDisplay(
        "RProjectileBlueprintDisplay",".?AVRProjectileBlueprintDisplay@Moho@@",ProjectileDisplayFields);
    static BlueprintType<RProjectileBlueprintPhysics> projectilePhysics(
        "RProjectileBlueprintPhysics",".?AVRProjectileBlueprintPhysics@Moho@@",ProjectilePhysicsFields);
    static BlueprintType<RPropBlueprintDisplay> propDisplay(
        "RPropBlueprintDisplay",".?AVRPropBlueprintDisplay@Moho@@",PropDisplayFields);
    static BlueprintType<RPropBlueprintDefense> propDefense(
        "RPropBlueprintDefense",".?AVRPropBlueprintDefense@Moho@@",PropDefenseFields);
    static BlueprintType<RPropBlueprintEconomy> propEconomy(
        "RPropBlueprintEconomy",".?AVRPropBlueprintEconomy@Moho@@",PropEconomyFields);
    static BlueprintType<RPropBlueprintPhysics> propPhysics(
        "RPropBlueprintPhysics",".?AVRPropBlueprintPhysics@Moho@@",PropPhysicsFields);
    static BlueprintType<RProjectileBlueprint> projectile(
        "RProjectileBlueprint",".?AVRProjectileBlueprint@Moho@@",ProjectileFields);
    static BlueprintType<RPropBlueprint> prop(
        "RPropBlueprint",".?AVRPropBlueprint@Moho@@",PropFields);
    RegisterBlueprintArchive<RProjectileBlueprint,&RRuleGameRules::FindProjectile>();
    RegisterBlueprintArchive<RPropBlueprint,&RRuleGameRules::FindProp>();
}

RProjectileBlueprint::RProjectileBlueprint(const std::string& name,ISpec* spec)
    : REntityBlueprint(name,spec) {
    mCollisionShape=COLSHAPE_None;
    mCollisionTestType=COLLISIONTEST_Projectile;
}
gpg::RType* RProjectileBlueprint::GetClass() const { return gpg::RTYPE_Of<RProjectileBlueprint>(); }
gpg::RRef RProjectileBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }
void RProjectileBlueprint::ResolveResources() {
    mSpec->ResolveName(mSource);
    mSpec->ResolveName(mBlueprintId);
    ResolveMesh(mDisplay.mMeshBlueprint,mSource);
}
void RProjectileBlueprint::PostLoad() {
    REntityBlueprint::PostLoad();
    ResolveResources();
}
void RProjectileBlueprint::PostLoad(ResourceFactoryHost& host,BatchTextureCache& cache) {
    REntityBlueprint::PostLoad(host,cache);
    ResolveResources();
}

gpg::Vector3 RProjectileBlueprint::Position(CMersenneTwister& r) const {
    const auto& p=mPhysics;
    return {float(Offset(r,p.mPositionX,p.mPositionXRange)),
            float(Offset(r,p.mPositionY,p.mPositionYRange)),
            float(Offset(r,p.mPositionZ,p.mPositionZRange))};
}
gpg::Vector3 RProjectileBlueprint::Direction(CMersenneTwister& r) const {
    const auto& p=mPhysics;
    return {float(Offset(r,p.mDirectionX,p.mDirectionXRange)),
            float(Offset(r,p.mDirectionY,p.mDirectionYRange)),
            float(Offset(r,p.mDirectionZ,p.mDirectionZRange))};
}
double RProjectileBlueprint::Lifetime(CMersenneTwister& r) const {
    return Offset(r,mPhysics.mLifetime,mPhysics.mLifetimeRange);
}
double RProjectileBlueprint::InitialSpeed(CMersenneTwister& r) const {
    return Offset(r,mPhysics.mInitialSpeed,mPhysics.mInitialSpeedRange);
}
double RProjectileBlueprint::MaxSpeed(CMersenneTwister& r) const {
    return Offset(r,mPhysics.mMaxSpeed,mPhysics.mMaxSpeedRange);
}
double RProjectileBlueprint::Acceleration(CMersenneTwister& r) const {
    return Offset(r,mPhysics.mAcceleration,mPhysics.mAccelerationRange);
}
double RProjectileBlueprint::TurnRate(CMersenneTwister& r) const {
    return Offset(r,mPhysics.mTurnRate,mPhysics.mTurnRateRange);
}
double RProjectileBlueprint::MeshScale(CMersenneTwister& r) const {
    return Offset(r,mDisplay.mUniformScale,mDisplay.mMeshScaleRange);
}
double RProjectileBlueprint::MeshScaleVelocity(CMersenneTwister& r) const {
    return Offset(r,mDisplay.mMeshScaleVelocity,mDisplay.mMeshScaleVelocityRange);
}
gpg::Vector3 RProjectileBlueprint::RotationalVelocity(CRandomStream& r) const {
    gpg::Vector3 axis{float(r.Gaussian()),float(r.Gaussian()),float(r.Gaussian())};
    draw::Normalize(axis);
    // Unlike the scalar getters, spin rounds the spread before adding the base rate.
    const float extent=mPhysics.mRotationalVelocityRange;
    const float speed=mPhysics.mRotationalVelocity+float(RandomRange(r.mTwister,-extent,extent));
    return axis*(speed*0.01745329238474369f);
}

RPropBlueprint::RPropBlueprint(const std::string& name,ISpec* spec)
    : REntityBlueprint(name,spec) { mCollisionTestType=COLLISIONTEST_Prop; }
gpg::RType* RPropBlueprint::GetClass() const { return gpg::RTYPE_Of<RPropBlueprint>(); }
gpg::RRef RPropBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }
void RPropBlueprint::PostLoad() {
    REntityBlueprint::PostLoad();
    ResolveMesh(mDisplay.mMeshBlueprint,mSource);
}
void RPropBlueprint::PostLoad(ResourceFactoryHost& host,BatchTextureCache& cache) {
    REntityBlueprint::PostLoad(host,cache);
    ResolveMesh(mDisplay.mMeshBlueprint,mSource);
}
} // namespace Moho
