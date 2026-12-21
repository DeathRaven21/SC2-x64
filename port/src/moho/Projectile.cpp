#include "Projectile.h"
#include "BlueprintType.h"
#include "GridLine.h"
#include "InstanceCounter.h"
#include "ProjectileBlueprint.h"
#include "Sim.h"

namespace Moho {
namespace {
InstanceCounter projectileCount{"class Moho::Projectile"};
void DescribeProjectile(BlueprintType<Projectile>& type) {
    type.Base<Entity>();                                                       // 0x78e770
    Projectile sample;
    auto offset=[&](float& field) {
        return reinterpret_cast<std::uintptr_t>(&field)-reinterpret_cast<std::uintptr_t>(&sample);
    };
    type.Field<float>("Damage",offset(sample.mDamage),"Damage per hit (configured by weapon)",1);
    type.Field<float>("DamageRadius",offset(sample.mDamageRadius),
                      "Radius to inflict damage within (configured by weapon)",1);
    type.mVersion=1;
}
} // namespace

Projectile::Projectile() { projectileCount.Update(1); }
Projectile::Projectile(Sim& sim) : Entity(sim,0x400) { projectileCount.Update(1); }
Projectile::Projectile(Sim& sim,RProjectileBlueprint& bp,EntId id)
    : Entity(sim,bp,id,0x400) { projectileCount.Update(1); }
Projectile::~Projectile() { projectileCount.Update(-1); }
int Projectile::InstanceCount() { return projectileCount.Update(0); }

RProjectileBlueprint* Projectile::GetProjectileBlueprint() const {
    return static_cast<RProjectileBlueprint*>(mConstant.mBlueprint);
}

void Projectile::SetLifetime(float seconds) {
    int ticks=RoundToInt(seconds*10.f);
    mExpirationTick=int(unsigned(mSim->mTick)+unsigned(ticks));
}

void Projectile::RegisterReflection() {
    Entity::RegisterReflection();
    CProjectileAttributes::RegisterReflection();
    static BlueprintType<Projectile> type("Projectile",".?AVProjectile@Moho@@",DescribeProjectile);
}
gpg::RType* Projectile::GetClass() const { return gpg::RTYPE_Of<Projectile>(); }
gpg::RRef Projectile::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
