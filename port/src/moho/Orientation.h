#pragma once
#include "RotationMath.h"

namespace Moho::draw {

Rotation Orientation(float yaw,float pitch);                                  // 0x541e50
Rotation OrientFromDir(gpg::Vector3 direction);                                // 0x541fd0
gpg::Vector3 Direction(float yaw,float pitch);                                 // 0x542160
void BuildAxes(VAxes3& out,gpg::Vector3 direction);                            // 0x542190
void HorizontalAxes(VAxes3& out,gpg::Vector3 direction);                       // 0x5421c0
inline double Heading(gpg::Vector3 d) { return Atan2(d.x,d.z); }              // 0x70e960
double Pitch(gpg::Vector3 direction);                                         // 0x542240
double Pitch(Rotation orientation);                                            // 0x5422c0
void AlignUp(Rotation& orientation,gpg::Vector3 up);                          // 0x542350
gpg::Vector3 ToLocalPoint(const Pose&,gpg::Vector3);                          // 0x710270
Rotation Inverse(Rotation);                                                    // 0x711980
double ApproxAcos(double);                                                      // 0x711a30
double ApproxAsin(float);                                                      // 0x5436e0
Rotation AlignDirections(gpg::Vector3 from,gpg::Vector3 to);                   // 0x543720

} // namespace Moho::draw
