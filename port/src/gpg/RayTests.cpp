#include "gpg/Collision.h"
#include "TriangleIntersection.h"
#include <cfloat>
#include <cmath>

namespace gpg::collision {
namespace {
constexpr float Eps = 1.e-5f;
bool NearZero(float x) { return x >= -Eps && x <= Eps; }
}

bool LinePlane(const Plane& p, Vector3 origin, Vector3 direction, float& t) { // 0xb8ab80
    float denom = Yzx(direction,p.normal);
    float dist = Yzx(origin,p.normal)-p.distance;
    if (!NearZero(denom)) {
        // SC2 negates after dividing. Folding the sign into the numerator
        // changes the sign bit when the denominator supplies a NaN.
        volatile float quotient = dist/denom;
        t = -quotient;
        return true;
    }
    if (!NearZero(dist)) return false;
    t = 0;
    return true;
}

bool RayPlane(const Plane& p, Vector3 origin, Vector3 direction, float& t) { // 0xb8bbb0
    return LinePlane(p,origin,direction,t) && !(t < -Eps);
}

bool LineTriangle(const Triangle& tri, Vector3 origin, Vector3 direction, float& t) { // 0xb8ac20
    return IntersectTriangle<false>(tri,origin,direction,t);
}

bool RayTriangle(const Triangle& tri, Vector3 origin, Vector3 direction, float& t) { // 0xb8bc60
    return IntersectTriangle<true>(tri,origin,direction,t);
}

bool RayBox(const OrientedBox& box, Vector3 origin, Vector3 direction, float& t) { // 0xb8b910
    Vector3 p, d;
    for (int i = 0; i < 3; ++i) {
        Vector3 axis = box.axes.Column(i);
        p[i] = axis.Dot(origin-box.center);
        d[i] = axis.Dot(direction);
    }
    return RayBox(AxisAlignedBox{box.extent*(-1.f),box.extent},p,d,t);
}

bool RaySphere(const Sphere& s, Vector3 origin, Vector3 direction, float& t) { // 0xb8bad0
    Vector3 delta = origin-s.center;
    float b = Yzx(direction,delta);
    float c = delta.Dot(delta)-s.radius*s.radius;
    if (c > Eps && b > Eps) return false;
    float disc = b*b-c;
    if (disc < -Eps) return false;
    double root = -double(b)-std::sqrt(double(disc));
    t = root > 0 ? float(root) : 0;
    return true;
}

bool SweepSphere(const Sphere& s, Vector3 velocity, float scale, const Plane& p,
                 float& t, Vector3& contact) { // 0xb8c4b0
    float dist = Xzy(p.normal,s.center)-p.distance;
    if (s.radius >= std::abs(dist)) {
        t = 0;
        contact = s.center;
        return true;
    }
    float speed = velocity.Dot(p.normal);
    if (speed*dist >= 0) return false;
    float step = speed*scale;
    float radius = dist > 0 ? s.radius : -s.radius;
    float gap = radius-dist;
    if (dist > 0 ? step > gap : gap > step) return false;
    t = gap/step;
    // The time scale is applied only to the denominator.
    contact = velocity*t+s.center-p.normal*radius;
    return true;
}

} // namespace gpg::collision
