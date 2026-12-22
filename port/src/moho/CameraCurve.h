#pragma once
#include "gpg/Geometry.h"

namespace Moho {
// The rows are coefficients of t^3, t^2, t and 1. Each column
// contributes the weight of one point or tangent.
gpg::Vector3 EvaluateCameraCurve(const gpg::Matrix4& basis,float t,
                                 gpg::Vector3 a,gpg::Vector3 b,
                                 gpg::Vector3 c,gpg::Vector3 d);              // 0x9c86b0
} // namespace Moho
