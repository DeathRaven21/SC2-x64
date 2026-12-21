#pragma once
#include "DrawMath.h"
#include "LuaBindings.h"

namespace Moho {
namespace draw {

// 0x1098040..0x1098110. All six derived constants use the rounded float Pi.
inline constexpr float Pi=0x1.921fb6p+1f;                                     // atan(1)*4
inline constexpr float TwoPi=Pi*2;
inline constexpr float HalfPi=Pi*.5f;
inline constexpr float InvPi=1.f/Pi;
inline constexpr float InvTwoPi=1.f/TwoPi;
inline constexpr float RadiansPerDegree=Pi/180.f;
inline constexpr float DegreesPerRadian=180.f/Pi;

double Asin(float value);                                                      // 0x7eb770
double Acos(double value);                                                     // 0x50da30
Rotation AxisAngle(gpg::Vector3 axis,float radians);                           // 0x50da70, 0x50dac0
gpg::Vector3 RotateY(Rotation);                                                // 0x50db10
gpg::Vector3 RotateZ(Rotation);                                                // 0x50db90
gpg::Vector3 RotateX(Rotation);                                                // 0x50dc10
bool SetMagnitude(gpg::Vector3& vector,float magnitude);                      // 0x50dcd0
double LengthSq(Point2);                                                      // 0x50dd50
float DistanceSq(Point2,Point2);                                              // 0x50dd60
float LengthSqXZ(gpg::Vector3);                                               // 0x50dd90
float DistanceSqXZ(gpg::Vector3,gpg::Vector3);                                // 0x50ddb0
double LengthXZ(gpg::Vector3);                                                // 0x50dde0
double DistanceXZ(gpg::Vector3,gpg::Vector3);                                 // 0x50de10
double Length(Point2);                                                        // 0x50de50
double Distance(Point2,Point2);                                               // 0x50de80

} // namespace draw

extern const LuaBinding LuaVectorMathBindings[26];
void RegisterLuaVectorMath(lua_State*);

} // namespace Moho
