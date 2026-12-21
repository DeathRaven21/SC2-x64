#include "AiAttackerImpl.h"
#include "BuildOccupancy.h"
#include "Projectile.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include <limits>

namespace Moho {
Projectile* Entity::AsProjectile() { return dynamic_cast<Projectile*>(this); }

Projectile* CAiAttackerImpl::ChooseProjectile(UnitWeapon& weapon) const {
    if (!mUnit->mAttacker || !weapon.HasAmmo() || mUnit->mUnitVariable.mUnknown04[2] ||
        mUnit->HasState(UNITSTATE_Busy) || mUnit->HasState(UNITSTATE_InLinkup) ||
        mUnit->HasState(UNITSTATE_InKnockback)) return nullptr;

    const auto& bp=*weapon.mBlueprint;
    const auto& sim=*mUnit->mSim;
    float water=sim.mMap->WaterElevation();
    auto origin=mUnit->GetPosition();
    float radius=weapon.mAttributes.mMaxRadius;
    float tracking=radius*bp.mTrackingRadius;
    gpg::fastvector_n<SpatialHit,20> hits;
    sim.mOccupancy->QueryRadius(origin,radius>tracking ? radius:tracking,0x400,hits);

    Projectile* chosen=nullptr;
    float closest=std::numeric_limits<float>::infinity();
    for (const auto& hit:hits) {
        auto* p=hit.entity ? hit.entity->AsProjectile():nullptr;
        if (!p || p->mVariable.mUnknown115 || !mUnit->mArmy->IsEnemy(p->ArmyIndex())) continue;
        auto v=p->mVariable.mTransform28.position;
        if (!(weapon.mFlags7C&LAYER_Water) && water>=v.y) continue;
        if (!(weapon.mFlags7C&LAYER_Air) && v.y>water) continue;
        if (!weapon.CanTarget(p) || weapon.RangeCheck(p)!=0) continue;
        // The mark is compared against maximum health (+0x90), independent
        // of the projectile's remaining health (+0x8c).
        if (bp.mMarkProjectileTargets && p->mAssignedDamage>=p->mVariable.mUnknown1C[1]) continue;
        float x=origin.x-v.x,z=origin.z-v.z;
        float d=z*z+x*x;
        if (closest>d) { closest=d;chosen=p; }
    }
    if (chosen && bp.mMarkProjectileTargets) chosen->mAssignedDamage+=weapon.mAttributes.mDamage;
    return chosen;
}
} // namespace Moho
