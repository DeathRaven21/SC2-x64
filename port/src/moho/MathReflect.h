#pragma once
#include "TransformReflect.h"

namespace Moho {
using AxisAlignedBox3f=gpg::AxisAlignedBox;
using Vector2f=draw::Point2;
using VAxes3=gpg::Matrix3;       // row[0..2] hold the X, Y and Z axis vectors
using VMatrix4=gpg::Matrix4;
struct Vector2i {
    int x,y;
    double Length() const;                                                     // 0x5ec330
    double DistanceTo(const Vector2i&) const;                                   // 0x5ec3b0
};
struct Vector3i { int x,y,z; };
struct VEulers3 { float roll,pitch,yaw; };

static_assert(sizeof(Vector2i)==8 && sizeof(Vector3i)==12 && sizeof(Vector2f)==8);
static_assert(sizeof(VEulers3)==12 && sizeof(VAxes3)==36 && sizeof(AxisAlignedBox3f)==24);

void MATH_RegisterReflection();
const Vector2f& InvalidVector2f();                                             // 0x51c3b0
const gpg::Vector3& InfiniteVector3f();                                        // 0x51c6d0
const Quaternionf& ZeroQuaternionf();                                          // 0x51d760
const Quaternionf& InvalidQuaternionf();                                       // 0x51d7a0
const VMatrix4& InvalidMatrix4();                                              // 0x51fa40
} // namespace Moho
