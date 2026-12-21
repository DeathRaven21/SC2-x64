#pragma once
#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cfloat>
#include <cmath>

namespace gpg::collision {

// Geometree 0x494e60 uses a smaller, strict threshold for the parallel
// tests. The GPG line and ray routines include both threshold endpoints.
template<bool Ray,bool Mesh=false>
bool IntersectTriangle(const Triangle& tri, Vector3 origin, Vector3 direction, float& t) {
    constexpr float Eps = Mesh ? 1.e-6f : 1.e-5f;
    auto nearZero=[](float x) { return Mesh ? std::fabs(x)<Eps : x>=-Eps && x<=Eps; };
    Vector3 u = tri.b-tri.a, v = tri.c-tri.a, n = Cross(u,v);
    float determinant = Yzx(direction,n);
    if (!nearZero(determinant)) {
        Vector3 delta = origin-tri.a, m = Cross(direction,delta);
        float a = Zyx(m,v), b = Yzx(m,u), distance = Zyx(delta,n);
        bool positive=determinant>Eps;
        if (positive) {
            b = -b;
            if (!Mesh) distance = -distance;
        } else {
            a = -a;
            determinant = -determinant;
        }
        if (!(a >= 0 && b >= 0 && determinant >= b+a)) return false;
        // SC2 checks the numerator before dividing by the determinant.
        if (Ray && !(distance >= -Eps)) return false;
        if (Mesh && positive) {
            volatile float quotient=distance/determinant;
            t=-quotient;
        } else t = distance/determinant;
        return true;
    }

    Vector3 a = tri.a-origin, b = tri.b-origin, c = tri.c-origin;
    if (!nearZero(Zyx(a,n))) return false;
    float ba = Zyx(b,a), ca = Zyx(c,a), cb = Zyx(c,b);
    if (cb*ca-Zyx(c,c)*ba > -Eps && cb*ba-Zyx(b,b)*ca > -Eps) {
        t = 0;
        return true;
    }
    Vector3 k = Cross(direction,n);
    float length = Zyx(direction,direction);
    float low = FLT_MAX, high = -FLT_MAX;
    auto edge = [&](Vector3 p, Vector3 q, bool first) {
        float x = Zyx(k,p), y = Zyx(k,q);
        if (!(y*x <= -Eps)) return;
        Vector3 d = p*y-q*x;
        // The coplanar ray can write t and still reject all intersections.
        t = (first && !Ray ? Yzx(direction,d) : Zyx(d,direction))/((y-x)*length);
        if (first || !(t > low)) low = t;
        if (first || t > high) high = t;
    };
    edge(a,b,true);
    edge(b,c,false);
    edge(a,c,false);
    if (low == FLT_MAX || (Ray && low < -Eps)) return false;
    t = !Ray && high < 0 ? high : low;
    return true;
}

} // namespace gpg::collision
