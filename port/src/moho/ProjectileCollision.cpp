#include "ProjectileCollision.h"
#include "EntityMesh.h"
#include "EntityScript.h"
#include "Projectile.h"
#include "ProjectileBlueprint.h"
#include "SharedRandom.h"
#include "Shield.h"
#include "SimArmy.h"
#include <stdexcept>

namespace Moho {
Entity* TrackedEntity(const Projectile& shot) {
    return shot.mTrackTarget && shot.mTarget.IsValid() ? shot.mTarget.mEntity.Get():nullptr;
}

gpg::Vector3 ProjectileTargetPosition(const Projectile& shot) {
    return shot.mTarget.mType==STITARGET_None ? gpg::Vector3{} : shot.mTarget.Position(false);
}

namespace {
bool Friendly(const Projectile& shot,const Entity& other) {
    return other.mArmy && other.mArmy->IsAlly(shot.ArmyIndex());
}

bool OtherProjectile(Projectile& shot,Entity& other) {                         // 0x78d0b0
    // Keep category lookup order, even when a later test rejects the pair.
    bool torpedo=other.HasCategory("TORPEDO");
    bool missile=other.HasCategory("MISSILE");
    bool direct=other.HasCategory("DIRECTFIRE");
    bool shotTorpedo=shot.HasCategory("TORPEDO");
    bool shotMissile=shot.HasCategory("MISSILE");
    bool shotDirect=shot.HasCategory("DIRECTFIRE");
    if (torpedo && (shotTorpedo || shotDirect)) return false;
    if (missile && !shot.HasCategory("ANTIMISSILE")) return false;
    if (direct && shotMissile) return false;
    if (shot.ArmyIndex()==other.ArmyIndex()) return false;
    auto* bp=shot.GetProjectileBlueprint();
    return !bp || !bp->mPhysics.mTrackTarget || !bp->mPhysics.mMustHitAssignedTarget ||
           TrackedEntity(shot)==&other;
}

bool ShieldTest(Projectile& shot,Entity& other) {                              // 0x78d3d0
    if (shot.ArmyIndex()==~0u || shot.HasCategory("STRATEGIC") || shot.HasCategory("EMP")) return false;
    if (Friendly(shot,other) && !shot.mCollideFriendly) return false;
    auto* shield=dynamic_cast<Shield*>(&other);                                // 0x8a8160, 0x67a470
    if (!shield) return true;
    if (shield->mSeen.Contains(&shot)) return false;                         // 0x8a8b60
    shield->mSeen.Insert(&shot);                                              // 0x8a8b40
    if (shield->mReflectChance>0) {
        auto* stream=other.mSim ? other.mSim->mRandom:nullptr;
        if (!TestEntityMethod(shot,"HasReflected")) {
            if (!stream) throw std::logic_error("shield reflection requires a simulation stream");
            if (RandomRange(stream->mTwister,0,1)<shield->mReflectChance)
                CallEntityMethod(*shield,"OnReflectProjectile",&shot);         // 0x78e330, 0x78eaf0
        }
    }
    return true;
}
} // namespace

bool ProjectileCollides(Projectile& shot,Entity& other) {
    switch (EntitySetting1D8(other)) {
        case COLLISIONTEST_Unit:                                            // 0x78d060
            return EntityFlag2B4(other) && (!Friendly(shot,other) || shot.mCollideFriendly);
        case COLLISIONTEST_Projectile: return OtherProjectile(shot,other);
        case COLLISIONTEST_Prop: return true;
        case COLLISIONTEST_Shield: return ShieldTest(shot,other);
        case COLLISIONTEST_Script: return TestEntityMethod(other,"OnProjectileCollisionCheck",&shot);
        default: return false;
    }
}
} // namespace Moho