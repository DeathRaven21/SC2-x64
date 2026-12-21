#pragma once
#include "Frustum.h"
#include <array>
#include <cstdint>

namespace Moho::draw {

// The original Box3 stores three contiguous axis vectors. Each is a column
// of the scalar-first rotation's matrix, so the memory order differs from
// gpg::OrientedBox::axes.
struct Box3f {
    gpg::Vector3 center,axis[3],extent;
};
static_assert(sizeof(Box3f)==60);

bool Overlaps(const gpg::AxisAlignedBox&,const gpg::Sphere&);                   // 0x4993a0
double Power(float base,float exponent);                                      // 0x499490
double LengthSquared(gpg::Vector3);                                           // 0x499560
gpg::Vector4 Broadcast(float);                                                // 0x4996d0
std::array<uint32_t,4> PositiveMask(int x,int y,int z);                        // 0x4996f0
const gpg::AxisAlignedBox& EmptyBox();                                         // 0x499ec0
gpg::Matrix3 RotationAxes(const Rotation&);                                    // 0x51de30
Box3f TransformBox(const gpg::AxisAlignedBox&,const Pose&);                    // 0x49a000
const gpg::Sphere& InvalidSphere();                                            // 0x49a350
Frustum BoxFrustum(const Box3f&);                                             // 0x49a4a0

} // namespace Moho::draw
