#pragma once
#include "gpg/Geometry.h"

namespace Moho {
class Unit;
// Sim owns the constants object, allocated with these defaults at 0x874dfb.
struct SPhysConstants {
    gpg::Vector3 mGravity{0,-4.9f,0};
    float mWaterDensity=.988f,mAirDensity=0;
    gpg::Vector3 BombDropPoint(gpg::Vector3 position,gpg::Vector3 velocity,
                               gpg::Vector3 target) const;                     // 0x703aa0
    bool BallisticAngles(gpg::Vector3 source,gpg::Vector3 target,float speed,
                         float* high,float* low) const;                       // 0x693520
};
gpg::Vector3 BombDropPoint(const Unit&,gpg::Vector3 target);                 // 0x7dc990
} // namespace Moho
