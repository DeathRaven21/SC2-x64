#pragma once
#include "MathReflect.h"

namespace Moho::draw {

double Atan2(float y,float x);                                                // 0x51f780
float& Component(Rotation&,int index);                                       // 0x51f110
Rotation Negate(const Rotation&);                                             // 0x51f120
double Dot(const Rotation&,const Rotation&);                                 // 0x51f170
double Length(const Rotation&);                                              // 0x51f610
void Normalize(Rotation&);                                                    // 0x51f1a0
bool Equal(const Rotation&,const Rotation&);                                 // 0x51f2c0
bool Equal(gpg::Vector3,gpg::Vector3);                                      // 0x51f590
Rotation RotationZ(float radians);                                            // 0x51f7d0
Rotation RotationX(float radians);                                            // 0x51f800
Rotation RotationY(float radians);                                            // 0x51f830
Rotation Multiply(const Rotation& a,const Rotation& b);                       // 0x51f860
Rotation ToRotation(const VAxes3&);                                           // 0x51cd20
Rotation ToRotation(VEulers3);                                                // 0x51cea0
bool LimitAngle(Rotation&,float radians);                                     // 0x51d050
Rotation StepRotation(const Rotation& from,const Rotation& to,
                      float radians,bool& reached);                           // 0x51d140
Rotation Slerp(const Rotation& from,const Rotation& to,float t);              // 0x51d4c0
VEulers3 ToEuler(const VAxes3&);                                              // 0x51daa0
VAxes3 AxesFromEuler(VEulers3);                                               // 0x51df70
void Orthonormalize(VAxes3&);                                                 // 0x51dfc0
bool IsOrthonormal(const VAxes3&);                                           // 0x51e0f0
const VAxes3& IdentityAxes();                                                 // 0x51e400
void BuildAxes(VAxes3& out,gpg::Vector3 direction,gpg::Vector3 up);          // 0x51e470

} // namespace Moho::draw
