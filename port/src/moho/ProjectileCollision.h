#pragma once
#include "gpg/Geometry.h"

namespace Moho {
class Projectile;
class Entity;

Entity* TrackedEntity(const Projectile&);                                     // 0x78b5e0
gpg::Vector3 ProjectileTargetPosition(const Projectile&);                    // 0x78b610
// May invoke simulation script or add the projectile to a shield's seen set.
bool ProjectileCollides(Projectile&,Entity& other);                          // 0x78cfd0
void CheckProjectileCollision(Projectile&);                                    // 0x78bf30
} // namespace Moho