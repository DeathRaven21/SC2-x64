#pragma once
#include "gpg/Geometry.h"

namespace gpg::collision {
// SC2 uses different SSE summation orders, including on different exits from
// one function. The letters give the order of the three dot-product terms.
inline float Zyx(Vector3 a, Vector3 b) { return a.z*b.z + a.y*b.y + a.x*b.x; }
inline float Xzy(Vector3 a, Vector3 b) { return a.x*b.x + a.z*b.z + a.y*b.y; }
inline float Yzx(Vector3 a, Vector3 b) { return a.y*b.y + a.z*b.z + a.x*b.x; }
inline Vector3 Cross(Vector3 a, Vector3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

// Shared edge test after both endpoints have failed the cone vertex test.
// Dot products are passed in because the unrolled SSE routines sum them differently.
inline bool ConeEdge(float u, float v, float squared, float dot, float constant, float k) {
    bool first = u >= 0, second = v >= 0;
    if (!first && !second) return false;
    float du = v-u;
    float quadratic = du*du-squared*k;
    if (!(quadratic < 0)) return false;
    float linear = u*du-dot*k;
    if (first && !(linear >= 0)) return false;
    if (second && !(-quadratic >= linear)) return false;
    if (!(first && second) && !(linear*du >= quadratic*u)) return false;
    return linear*linear >= quadratic*constant;
}
} // namespace gpg::collision
