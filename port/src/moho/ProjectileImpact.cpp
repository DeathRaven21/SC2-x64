#include "ProjectileImpact.h"
#include "Projectile.h"
#include "ArmyStats.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "STIMap.h"

namespace Moho {
namespace {
bool IsShield(const Entity& e) {
    return (e.mConstant.mEntity.value&0xf0000000u)==0x40000000u;
}
} // namespace

EImpactType ClassifyImpact(const Sim& sim,gpg::Vector3 position,Entity* e) {
    const bool submerged=position.y<sim.mMap->WaterElevation();
    if (e) {
        if (e->AsUnit()) {
            if (submerged) return IMPACT_UnitUnderwater;
            return e->mVariable.mLayer==LAYER_Air ? IMPACT_UnitAir:IMPACT_Unit;
        }
        if (e->AsProjectile()) return submerged ? IMPACT_ProjectileUnderwater:IMPACT_Projectile;
        if (!submerged && e->AsProp()) return IMPACT_Prop;
        if (IsShield(*e)) return IMPACT_Shield;
    }
    return submerged ? IMPACT_Underwater:IMPACT_Air;
}
const char* ImpactName(int type) {
    static constexpr const char* names[]{
        "Unknown","Terrain","Water","Air","Underwater","Projectile","ProjectileUnderwater",
        "Prop","Shield","Unit","UnitAir","UnitUnderwater"
    };
    return names[type>=IMPACT_Terrain && type<=IMPACT_UnitUnderwater ? type:0];
}
bool DirectHit(const SCommandTarget& target,int type,Entity* e) {
    if (target.mType==STITARGET_Entity) {
        if (!e || type<IMPACT_Projectile) return false;
        auto* wanted=target.Resolve();
        return wanted==e || wanted==e->mParent.Get();
    }
    if (target.mType==STITARGET_Position)
        return !e && type>=IMPACT_Terrain && type<=IMPACT_Underwater;
    return true;
}

void Projectile::Impact() {
    ScopedWeakPtr<Entity> launcher(Launcher());
    ScopedWeakPtr<Projectile> alive(this);
    auto* hit=mImpactEntity.Get();
    // 0x75b020 and 0x75ba50 pass the script table or Lua nil for terrain.
    CallEntityMethod(*this,"OnImpact",ImpactName(mImpactKind),hit ? hit->Table():LuaObject{});
    if (!alive.Get()) return;
    if (mTarget.mEntity.Get()) {
        auto* source=launcher.Get();
        if (source && source->mTrackWeaponStats && source->mArmy) {
            if (auto* stats=source->mArmy->GetStats()) {
                auto key="RealTimeStats_"+source->StatsName();
                key+=DirectHit(mTarget,mImpactKind,mImpactEntity.Get()) ? "_Shots_Hit":"_Shots_Missed";
                stats->Add(key.c_str(),1);
            }
        }
        hit=mImpactEntity.Get();
        const bool direct=DirectHit(mTarget,mImpactKind,hit);
        const bool intercepted=mImpactKind==IMPACT_Projectile || mImpactKind==IMPACT_ProjectileUnderwater ||
                               (hit && IsShield(*hit));
        Notify(EProjectileImpactEvent(direct ? 0:intercepted ? 2:1));
        if (!alive.Get()) return;
    }
    mImpactPosition={};
    mImpactEntity.Set(nullptr);
    mImpactKind=IMPACT_Invalid;
    mImpactTime=-1;
}
} // namespace Moho
