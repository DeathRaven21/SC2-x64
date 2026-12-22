#pragma once
#include "gpg/Geometry.h"

namespace Moho {
inline constexpr gpg::Matrix4 CameraHermiteBasis{{                            // 0x9c9b10
    {2,-2,1,1},{-3,3,-2,-1},{0,0,1,0},{1,0,0,0}
}};
double CameraZoomLog(float value);                                             // 0x9c9bd0

// The rows are coefficients of t^3, t^2, t and 1. Each column
// contributes the weight of one point or tangent.
gpg::Vector3 EvaluateCameraCurve(const gpg::Matrix4& basis,float t,
                                 gpg::Vector3 a,gpg::Vector3 b,
                                 gpg::Vector3 c,gpg::Vector3 d);              // 0x9c86b0
} // namespace Moho
