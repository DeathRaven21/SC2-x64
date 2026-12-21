#pragma once
#include "MathReflect.h"
#include <string>

namespace Moho::draw {

std::string Format(const gpg::Vector3&);                                      // 0x51e740
std::string Format(const gpg::Vector4&);                                      // 0x51e780
std::string Format(const Rotation&);                                          // 0x51e7c0
std::string Format(const VEulers3&);                                          // 0x51e880
std::string Format(const VAxes3&);                                            // 0x51e8c0
std::string Format(const Pose&);                                              // 0x521b80
VMatrix4 Multiply(const VMatrix4& a,const VMatrix4& b);                       // 0x51fa70
void MultiplyAffine(VMatrix4& out,const VMatrix4& a,const VMatrix4& b);       // 0x51faa0
bool Invert(VMatrix4&);                                                       // 0x51ffd0 / 0x520000 / 0x520030
VMatrix4 RotationMatrix(gpg::Vector3 axis,float radians);                      // 0x520120
VMatrix4 RotationMatrix(const Rotation&);                                     // 0x520160
double Cotangent(float radians);                                              // 0x520d50
double Tangent(float radians);                                                // 0x5214c0
VMatrix4 PerspectiveFov(float fov,float aspect,float nearZ,float farZ);       // 0x520d70
VMatrix4 PerspectiveOffCenter(float left,float right,float bottom,float top,
                              float nearZ,float farZ);                        // 0x520f00
VMatrix4 FromRows(Vector4f a,Vector4f b,Vector4f c,Vector4f d);                 // 0x521640 / 0x521750
Vector4f Swizzle(Vector4f,int x,int y,int z,int w);                            // 0x5218e0
float Lane(Vector4f,int index);                                               // 0x521930
bool Equal(const Pose&,const Pose&);                                          // 0x521c50
Pose Compose(const Pose& parent,const Pose& child);                            // 0x521c90

} // namespace Moho::draw
