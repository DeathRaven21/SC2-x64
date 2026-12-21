#pragma once
#include "Orientation.h"
#include "PhysConstants.h"

namespace Moho {
struct RProjectileBlueprintPhysics;

namespace draw {
gpg::Vector3 BallisticDirection(gpg::Vector3 source,gpg::Vector3 target,float pitch); // 0x693640
gpg::Vector3 LeadTarget(const RProjectileBlueprintPhysics*,const Pose&,float speed,
                        gpg::Vector3 target,gpg::Vector3 velocity);            // 0x708610
bool AimAngles(const gpg::Matrix3&,VEulers3& out);                              // 0x70a580
gpg::Vector3 Unrotate(Rotation,gpg::Vector3);                                  // 0x70b6a0
double AimHeading(Point2);                                                    // 0x70b6f0
double AimHeading(Rotation);                                                  // 0x70b710
float WrapAngle(double);                                                       // 0x70b790
} // namespace draw
} // namespace Moho
