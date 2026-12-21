#pragma once
#include "gpg/Geometry.h"
#include <cmath>
#include <limits>

namespace Moho::draw {

inline gpg::Vector3 Divide(gpg::Vector3 vector,float scale) {                  // 0x497d70
    if (scale!=0.f) return vector*(1.f/scale);
    constexpr float maximum=std::numeric_limits<float>::max();
    return {maximum,maximum,maximum};
}
inline gpg::Vector3& DivideInPlace(gpg::Vector3& vector,float scale) {           // 0x497de0
    return vector=Divide(vector,scale);
}
inline bool WithinTolerance(float value,float tolerance) {                     // 0x497f00
    return std::fabs(value)<tolerance;
}

} // namespace Moho::draw
