#include "WeaponBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "RandomStream.h"
#include "SimPrecision.h"
#include "SerializedEnum.h"
#include "gpg/RVectorType.h"
#include <cmath>
#include <limits>

namespace Moho {

void RWeaponBlueprintFireCaps::PostLoad() {
    // A single layer value is reused across the fields. The original
    // ignores parse failure, preserving the preceding value on bad input.
    ELayer value=LAYER_None;
    auto ref=gpg::REF_MakeDynamic(&value);                                     // 0x5ac3a0
    auto parse=[&](ELayer layer,const std::string& text) {
        if (text.empty()) return;
        ref.mType->SetLexical(ref,text.c_str());
        mLayers[layer]=value;
    };
    parse(LAYER_Air,mAir);
    parse(LAYER_Land,mLand);
    parse(LAYER_Seabed,mSeabed);
    parse(LAYER_Sub,mSub);
    parse(LAYER_Water,mWater);
}

ELayer RWeaponBlueprintFireCaps::Get(ELayer layer) const {
    auto it=mLayers.find(layer);
    return it==mLayers.end() ? LAYER_None : it->second;
}

void RWeaponBlueprintDisallow::PostLoad() {
    auto parse=[&](ELayer layer,const std::string& text) {
        if (text.empty()) return;
        auto* rules=dynamic_cast<RRuleGameRules*>(mSpec);
        if (!rules) throw std::runtime_error("weapon categories require game rules");
        auto category=rules->ParseCategory(text.c_str());
        mLayers[layer]=category;
    };
    parse(LAYER_Air,mAir);
    parse(LAYER_Land,mLand);
    parse(LAYER_Seabed,mSeabed);
    parse(LAYER_Sub,mSub);
    parse(LAYER_Water,mWater);
    parse(LAYER_All,mDefault);
}

EntityCategory RWeaponBlueprintDisallow::Get(ELayer layer) const {
    auto it=mLayers.find(layer);
    if (it==mLayers.end()) it=mLayers.find(LAYER_All);
    return it==mLayers.end() ? EntityCategory{} : it->second;
}

gpg::RType* RWeaponBlueprint::GetClass() const { return gpg::RTYPE_Of<RWeaponBlueprint>(); }
gpg::RRef RWeaponBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }

void RWeaponBlueprint::PostLoad() {
    mFireTargetLayerCaps.PostLoad();
    mTargetRestrictByLayer.PostLoad();
}

double RWeaponBlueprint::MuzzleVelocity(float distance,CRandomStream* rng) const {
    // 0x5a8920 retains the random offset and distance reduction on
    // the x87 stack. The simulation worker rounds each operation.
    if (SimPrecision::Single()) {
        // _PC_24 limits the significand only. A tiny distance ratio
        // can still have a representable root after the division.
        auto single=[](double v) -> double {
            using limits=std::numeric_limits<float>;
            if (v==0 || (std::abs(v)>=limits::min() && std::abs(v)<=limits::max()))
                return float(v);
            if (!std::isfinite(v)) return v;
            int exponent;
            float fraction=float(std::frexp(v,&exponent));
            return std::ldexp(double(fraction),exponent);
        };
        double velocity=mMuzzleVelocity;
        if (rng && mMuzzleVelocityRandom!=0)
            velocity=single(velocity+single(rng->Gaussian()*mMuzzleVelocityRandom));
        if (mMuzzleVelocityReduceDistance>distance) {
            double ratio=single(double(distance)/mMuzzleVelocityReduceDistance);
            velocity=single(velocity*single(std::sqrt(ratio)));
        }
        return velocity;
    }
    double velocity=mMuzzleVelocity;
    if (rng && mMuzzleVelocityRandom!=0) velocity+=rng->Gaussian()*mMuzzleVelocityRandom;
    if (mMuzzleVelocityReduceDistance>distance)
        velocity*=std::sqrt(double(distance)/mMuzzleVelocityReduceDistance);
    return velocity;
}

namespace {
void RegisterWeaponEnums() {
    static constexpr gpg::REnumValue arcs[]={
        {RULEUBA_None,"RULEUBA_None"},{RULEUBA_LowArc,"RULEUBA_LowArc"},{RULEUBA_HighArc,"RULEUBA_HighArc"}};
    static constexpr gpg::REnumValue targets[]={
        {RULEWTT_Unit,"RULEWTT_Unit"},{RULEWTT_Projectile,"RULEWTT_Projectile"},{RULEWTT_Prop,"RULEWTT_Prop"}};
    static constexpr gpg::REnumValue ranges[]={
        {UWRC_Undefined,"UWRC_Undefined"},{UWRC_DirectFire,"UWRC_DirectFire"},{UWRC_IndirectFire,"UWRC_IndirectFire"},
        {UWRC_AntiAir,"UWRC_AntiAir"},{UWRC_AntiNavy,"UWRC_AntiNavy"},{UWRC_Countermeasure,"UWRC_Countermeasure"},
        {UWRC_Maximum,"UWRC_Maximum"}};
    static detail::SerializedEnumInfo arc(typeid(ERuleBPWeaponBallisticArc),"ERuleBPWeaponBallisticArc",
        ".?AW4ERuleBPWeaponBallisticArc@Moho@@",nullptr,arcs,std::size(arcs));
    static detail::SerializedEnumInfo target(typeid(ERuleBPWeaponTargetType),"ERuleBPWeaponTargetType",
        ".?AW4ERuleBPWeaponTargetType@Moho@@",nullptr,targets,std::size(targets));
    static detail::SerializedEnumInfo range(typeid(WeaponRangeCategory),"WeaponRangeCategory",
        ".?AW4WeaponRangeCategory@Moho@@",nullptr,ranges,std::size(ranges));
}

// Keep the labels, descriptions and declaration order from the four
// reflected records. Use offsets in native objects for script conversion.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#define WEAPON_FIELD(label,doc) type.Field<decltype(T::m##label)>(#label,offsetof(T,m##label),doc)
void FireCaps(BlueprintType<RWeaponBlueprintFireCaps>& type) {                 // 0x5a9270
    using T=RWeaponBlueprintFireCaps;
    WEAPON_FIELD(Air,"Valid fire target layers when in the air layer.");
    WEAPON_FIELD(Land,"Valid fire target layers when in the land layer.");
    WEAPON_FIELD(Seabed,"Valid fire target layers when in the seabed layer.");
    WEAPON_FIELD(Sub,"Valid fire target layers when in the sub layer.");
    WEAPON_FIELD(Water,"Valid fire target layers when in the water layer.");
}

void Disallow(BlueprintType<RWeaponBlueprintDisallow>& type) {                 // 0x5a9420
    using T=RWeaponBlueprintDisallow;
    WEAPON_FIELD(Air,"Valid fire target layers when in the air layer.");
    WEAPON_FIELD(Land,"Valid fire target layers when in the land layer.");
    WEAPON_FIELD(Seabed,"Valid fire target layers when in the seabed layer.");
    WEAPON_FIELD(Sub,"Valid fire target layers when in the sub layer.");
    WEAPON_FIELD(Water,"Valid fire target layers when in the water layer.");
    WEAPON_FIELD(Default,"Valid fire target layers when in any layer.");
}

void Ammo(BlueprintType<RWeaponBlueprintAmmo>& type) {                         // 0x5a95f0
    using T=RWeaponBlueprintAmmo;
    WEAPON_FIELD(BuildTime,"Time to build this weapons ammo.");
    WEAPON_FIELD(EnergyCost,"Energy cost to build this weapons ammo.");
    WEAPON_FIELD(InitialStored,"Number of initial ammo stored on this weapon");
    WEAPON_FIELD(MassCost,"Mass cost to build this weapons ammo.");
    WEAPON_FIELD(MaxStorage,"This weapon can only hold this many counted projectiles");
}

void Weapon(BlueprintType<RWeaponBlueprint>& type) {                           // 0x5a97b0
    using T=RWeaponBlueprint;
    type.Base<RBlueprint>();
    WEAPON_FIELD(AboveWaterFireOnly,"This weapon will only fire if it is above water");
    WEAPON_FIELD(AboveWaterTargetsOnly,"This weapon will only at targets above water");
    WEAPON_FIELD(AlwaysRecheckTarget,
        "Always recheck for better target regardless of whether you already have one or not.");
    WEAPON_FIELD(Ammo,"Ammo definition for this weapon");
    WEAPON_FIELD(AttackGroundTries,
        "This determines the number of shots at a ground target before moving on to the next target");
    WEAPON_FIELD(AutoInitiateAttackCommand,
        "Flag to specify if the unit will initate an attack command when idle if an enemy target comes within "
        "firing/tracking range.");
    WEAPON_FIELD(AutoInitiateAttackOnPatrol,
        "Flag to specify if the unit will initate an attack command when on patrol if an enemy target comes within "
        "firing/tracking range.");
    WEAPON_FIELD(BallisticArc,"High or low arc for projectiles");
    WEAPON_FIELD(BeamPenetrates,"Beam weapon penetrates entities (doesn't stop at first hit)");
    WEAPON_FIELD(BelowWaterFireOnly,"This weapon will only fire if it is below water");
    WEAPON_FIELD(BelowWaterTargetsOnly,"This weapon will only at targets below water");
    WEAPON_FIELD(BombDropThreshold,"Threshold to release point before releasing ordinance?");
    WEAPON_FIELD(CannotAttackGround,"Weapon cannot attack ground positions");
    WEAPON_FIELD(CriticalChance,"Chance that when the weapon does damage, that the damage will be a critical hit.");
    WEAPON_FIELD(CriticalDamageMultiplier,
        "When a critical hit occurs, how much will the damage value be muliplied by.");
    WEAPON_FIELD(ChooseClosest,
        "Flag to specify if the weapon should choose the closest enemy when auto targeting.  Default to false.");
    WEAPON_FIELD(Damage,"How much damage to cause.");
    WEAPON_FIELD(DamageAreaDamage,"How much damage to cause in an area.");
    WEAPON_FIELD(DamageAreaType,"Type of damage the area damage deals.");
    WEAPON_FIELD(DamageRadius,"Radius to inflict damage in.");
    WEAPON_FIELD(DamageType,"Type of damage this weapon deals");
    WEAPON_FIELD(DisplayName,"The display name of this weapon.");
    WEAPON_FIELD(DummyWeapon,
        "True if the engine should not create an actual weapon for this blueprint. This is used for special damage "
        "like the Spiderbot's feet, where no real weapon exists, but we still want a consistent way to spec damage types etc.");
    WEAPON_FIELD(EffectiveRadius,"The effective range that this weapon really is.");
    WEAPON_FIELD(FiringRandomness,"How many degrees of arc can we randomly be off by (gaussian)");
    WEAPON_FIELD(FireTargetLayerCaps,
        "Map of layers and valid target layers that the weapon can fire to on that layer.");
    WEAPON_FIELD(FiringTolerance,"How accurate do we have to be aimed before we take a shot.  In degrees.");
    WEAPON_FIELD(HeadingArcCenter,"Center of firing arc for this weapon, in degrees. Default is 0");
    WEAPON_FIELD(HeadingArcRange,
        "Maximum angle from HeadingArcCenter, in degrees. Default is 180, meaning weapon can aim anywhere.");
    WEAPON_FIELD(CollideFriendly,"This determines whether the weapon affect ally units or not");
    WEAPON_FIELD(IgnoreIfDisabled,"Does not consider weapon when attacking targets if it is disabled");
    WEAPON_FIELD(InitiallyDisabled,"Is this weapon initially disabled?");
    WEAPON_FIELD(IsMelee,"Flag to specify if the weapon is a melee weapon  Default to false.");
    WEAPON_FIELD(HoverOverAttackRange,"The range needed to be for a hover attack to be considered close enough.");
    WEAPON_FIELD(KnockbackForce,"The force of the weapon when performing a knockback.");
    WEAPON_FIELD(Label,"The label to pass to scripts to id this weapon.");
    WEAPON_FIELD(LeadTarget,"True if weapon should lead its target when aiming.");
    WEAPON_FIELD(ManualFire,"Never fires automaticly.");
    WEAPON_FIELD(MarkProjectileTargets,
        "When choosing targets, mark the projectile with damage, and ignore projectile targets that already have "
        "enough damage assigned to them.");
    WEAPON_FIELD(MaxHeightDiff,
        "The maximum height diff range for the weapon. Keep in mind weapons are now cylinder in nature.");
    WEAPON_FIELD(MaximumBeamLength,
        "Allows the setting of the Maximum Beam length so beams and radius can be different. Default to MaxRadius.");
    WEAPON_FIELD(MaxRadius,"The maximum range we can be to fire at our target.");
    WEAPON_FIELD(MinRadius,"The minimum range we must be to fire at our target.");
    WEAPON_FIELD(MuzzleVelocity,"Weapon's muzzle velocity");
    WEAPON_FIELD(MuzzleVelocityRandom,"Random variation for muzzle velocity (gaussian)");
    WEAPON_FIELD(MuzzleVelocityReduceDistance,
        "Target distance at which weapon will start reducing muzzle velocity to maintain a higher firing arc.");
    WEAPON_FIELD(NeedPrep,"Weapon needs prep time.");
    WEAPON_FIELD(NeedToComputeBombDrop,"This to compute when to drop bomb?");
    WEAPON_FIELD(NukeWeapon,"Nuke weapon flag.");
    WEAPON_FIELD(AntiNukeWeapon,"Anti-Nuke weapon flag.");
    WEAPON_FIELD(PrefersNonPrimaryWeaponTarget,
        "Flag to specify if the weapon prefers to target what the primary weapon is not currently targetting.");
    WEAPON_FIELD(PrefersPrimaryWeaponTarget,
        "Flag to specify if the weapon prefers to target what the primary weapon is currently targetting.");
    WEAPON_FIELD(RequiresUniqueTarget,"This weapon will use a target no other weapon on this unit targets");
    WEAPON_FIELD(PrefersUniqueTarget,
        "This weapon will try to use a target no other weapon on this unit targets, it will if no other targets");
    WEAPON_FIELD(ProjectileId,"Blueprint Id for projectile, if any.");
    WEAPON_FIELD(ProjectileLifetime,
        "Lifetime for projectile in seconds. If 0, the projectile will use the lifetime from its own blueprint.");
    WEAPON_FIELD(ProjectileLifetimeUsesMultiplier,
        "Lifetime for projectile based on lifetime equation of Multiplier * (MaxRadius/MuzzleVelocity)");
    WEAPON_FIELD(ProjectilesPerOnFire,"How many projectiles will be fired per volley.");
    WEAPON_FIELD(RangeCategory,"The range category this weapon satisfies.");
    WEAPON_FIELD(RateOfFire,"How many shots/second we can fire.");
    WEAPON_FIELD(RequiresAmmo,"This projectile needs to be built and stored before the weapon can fire");
    WEAPON_FIELD(RequiresEnergy,"Weapon requires this much available energy to fire");
    WEAPON_FIELD(RequiresMass,"Weapon requires this much available mass to fire");
    WEAPON_FIELD(ReTargetOnMiss,"This weapon will find new target on miss events");
    WEAPON_FIELD(ScriptModule,"Module defining weapon's class.");
    WEAPON_FIELD(ScriptClass,"Name of weapon's class.");
    WEAPON_FIELD(SlavedToBody,
        "Flag to specify if the weapon is slaved to the unit body, thus requiring unit to face target to fire.");
    WEAPON_FIELD(SlavedToBodyArcRange,"Range of arc to be considered slaved to a target.");
    WEAPON_FIELD(StunChance,"Chance to stun a target on damage.");
    WEAPON_FIELD(StunDuration,"Duration to stun a target when stun chance occurs.");
    WEAPON_FIELD(StopOnPrimaryWeaponBusy,
        "Flag to specify to not make weapon active if the primary weapon has a current target.");
    WEAPON_FIELD(TargetCheckInterval,"Interval between checks for a new weapon target. Default is three seconds.");
    WEAPON_FIELD(TargetPriorities,"Target priority filter");
    WEAPON_FIELD(TargetRestrictByLayer,
        "Map of layers and valid target layers that the weapon can fire to on that layer.");
    WEAPON_FIELD(TargetRestrictDisallow,"Comma separated list of Entity Category that are always invalid targets.");
    WEAPON_FIELD(TargetRestrictOnlyAllow,"Comma separated list of Entity Category that are the only valid targets.");
    WEAPON_FIELD(TargetPathType,"Type of pathing terrain the weapon can hit; used for weapons that fire units");
    WEAPON_FIELD(TrackingRadius,
        "The range where we begin tracking a unit but will not fire yet; multiplier of the weapon's MaxRadius");
    WEAPON_FIELD(TargetType,"The type of entity this unit can target.");
    WEAPON_FIELD(Turreted,"This weapon is on a turret");
    WEAPON_FIELD(UIMinRangeVisualId,
        "Allows the UI to know what kind of minimum range indicator to draw for this weapon.");
    WEAPON_FIELD(UIMaxRangeVisualId,
        "Allows the UI to know what kind of maximum range indicator to draw for this weapon.");
    WEAPON_FIELD(UseFiringSolutionInsteadOfAimBone,
        "This weapon uses the recent firing solution to create projectile instead of the aim bone transform");
    WEAPON_FIELD(ValidateFiringTrajectory,
        "Does this weapon do a trajectory validation before being considered on target to begin firing?");
    WEAPON_FIELD(WeaponUnpacks,"Does this weapon have an unpack animation to play before firing?");
    WEAPON_FIELD(WeaponUnpackLocksMotion,"Does this weapon require the unit to be immobile before firing?");
    WEAPON_FIELD(YawOnlyOnTarget,"This weapon is considered on target if the yaw is facing the target");
}
#undef WEAPON_FIELD
#pragma clang diagnostic pop
} // namespace

void WEAPON_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    RegisterResourceId();
    SIM_RegisterEnums();
    gpg::RTYPE_RegisterStringVector();
    RegisterWeaponEnums();
    static BlueprintType<RWeaponBlueprintFireCaps> fire("RWeaponBlueprintFireCaps",
        ".?AVRWeaponBlueprintFireCaps@Moho@@",FireCaps);
    static BlueprintType<RWeaponBlueprintDisallow> disallow("RWeaponBlueprintDisallow",
        ".?AVRWeaponBlueprintDisallow@Moho@@",Disallow);
    static BlueprintType<RWeaponBlueprintAmmo> ammo("RWeaponBlueprintAmmo",".?AVRWeaponBlueprintAmmo@Moho@@",Ammo);
    static BlueprintType<RWeaponBlueprint> weapon("RWeaponBlueprint",".?AVRWeaponBlueprint@Moho@@",Weapon);
    RegisterBlueprintArchive<RWeaponBlueprint,&RRuleGameRules::FindWeapon>();   // 0x5aa0b0, 0x5aa1a0
}

} // namespace Moho
