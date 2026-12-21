#pragma once
#include "AniPose.h"

namespace Moho::draw {
// The 0x5effe0 SIMD path subtracts each diagonal term separately. Its
// addition order differs from the scalar Rotation::ToMatrix routine.
inline gpg::Matrix3 SkinAxes(const Quaternionf& q) {
    const auto [w,x,y,z]=q;
    float xx=x+x,yy=y+y,zz=z+z;
    return {{{1.f-yy*y-zz*z,yy*x-zz*w,yy*w+zz*x},
             {zz*w+yy*x,1.f-xx*x-zz*z,zz*y-xx*w},
             {zz*x-yy*w,xx*w+zz*y,1.f-xx*x-yy*y}}};
}
} // namespace Moho::draw
