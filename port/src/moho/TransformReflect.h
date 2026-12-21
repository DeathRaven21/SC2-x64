#pragma once
#include "Frustum.h"

namespace Moho {

// Names recovered from the original type registry. The camera and the
// world particle system use the same scalar-first transform layout.
using Vector4f=gpg::Vector4;
using Quaternionf=draw::Rotation;
using VTransform=draw::Pose;

void TRANSFORM_RegisterReflection();
const Vector4f& ZeroVector4f();                                                 // 0x51c9d0
const Vector4f& InvalidVector4f();                                              // 0x51ca10

} // namespace Moho
