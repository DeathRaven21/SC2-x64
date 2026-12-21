#pragma once
#include "DrawMath.h"
#include <xmmintrin.h>

namespace Moho::draw {

// The 32-bit D3DX look-at path normalizes with one Newton refinement
// of the SSE reciprocal square root. Its cross and dot products use wider
// intermediates. The x64 DLL can shift a projected UV or a shadow fringe.
inline gpg::Matrix4 ViewMatrix(gpg::Vector3 eye,gpg::Vector3 center,gpg::Vector3 vertical) {
    auto axis=[](gpg::Vector3 v) {
        float square=v.Dot(v);
        if (!square) return gpg::Vector3{};
        float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(square)));
        return v*((r*.5f)*(3.f-square*r*r));
    };
    auto cross=[](gpg::Vector3 a,gpg::Vector3 b) {
        return gpg::Vector3{float(double(a.y)*b.z-double(a.z)*b.y),
                            float(double(a.z)*b.x-double(a.x)*b.z),
                            float(double(a.x)*b.y-double(a.y)*b.x)};
    };
    const auto back=axis(eye-center);
    const auto right=axis(cross(vertical,back));
    const auto up=cross(back,right);
    return {{{right.x,up.x,back.x,0},
             {right.y,up.y,back.y,0},
             {right.z,up.z,back.z,0},
             {float(-Dot(eye,right)),float(-Dot(eye,up)),float(-Dot(eye,back)),1}}};
}
} // namespace Moho::draw
