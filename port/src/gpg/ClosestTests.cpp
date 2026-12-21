#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cmath>

namespace gpg::collision {
namespace {
constexpr float Eps = 1.e-5f;
Vector3 PlaneOffset(const Plane& p, Vector3 point) {
    float t = (p.normal.Dot(point)-p.distance)/p.normal.Dot(p.normal);
    return p.normal*t;
}
}

float ClosestPoint(const Plane& plane, Vector3 p, Vector3& nearest) { // 0xb8d020
    Vector3 offset = PlaneOffset(plane,p);
    nearest = p-offset;
    return offset.Dot(offset);
}

// 0xb8d0f0. The first line uses an origin and direction, the second two
// endpoints. Neither parameter is clamped. If the second line is degenerate,
// SC2 uses an unnormalized projection for the parameter on the first.
float ClosestLines(Vector3 origin, Vector3 dir, Segment edge, Vector3& first, Vector3& second,
                   float& t, float& u) {
    Vector3 v = edge.b-edge.a, w = edge.a-origin;
    float a = Xzy(v,v), b = dir.Dot(dir), e = Zyx(dir,w);
    if (a <= Eps) {
        u = 0;
        t = e;
    } else {
        float d = Xzy(w,v), c = Xzy(dir,v);
        float det = b*a-c*c;
        u = det >= -Eps && det <= Eps ? 0 : (c*e-d*b)/det;
        t = (u*c+e)/b;
    }
    second = edge.a+v*u;
    first = origin+dir*t;
    Vector3 delta = second-first;
    return Zyx(delta,delta);
}

float ClosestSegmentTriangle(Segment s, const Triangle& tri, Vector3 normal,
                             Vector3& first, Vector3& second) { // 0xb8d760
    Vector3 dir = s.b-s.a;
    double dot = double(normal.z)*dir.z + double(normal.y)*dir.y + double(normal.x)*dir.x;
    float t, u, distance;
    if (std::abs(dot) > Eps && LineTriangle(tri,s.a,dir,t)) {
        first = second = s.a+dir*t;
        distance = 0;
    } else {
        distance = ClosestLines(s.a,dir,{tri.a,tri.b},first,second,t,u);
        auto check = [&](Segment edge) {
            Vector3 p,q;
            float r;
            float candidate = ClosestLines(s.a,dir,edge,p,q,r,u);
            if (distance > candidate) {
                distance = candidate;
                t = r;
                first = p;
                second = q;
            }
        };
        check({tri.b,tri.c});
        check({tri.c,tri.a});
    }
    if (t < -Eps || t > 1.00001f) {
        first = t < -Eps ? s.a : s.b;
        return ClosestPoint(tri,first,second);
    }
    return distance;
}

float ClosestSegmentPlane(Segment s, const Plane& p, Vector3& first, Vector3& second,
                          float& t) { // 0xb8da30
    Vector3 d = s.b-s.a;
    float denom = p.normal.Dot(d);
    if (denom >= -Eps && denom <= Eps) {
        first = s.a;
        t = 0;
    } else {
        t = (p.distance-Zyx(p.normal,s.a))/denom;
        if (t < 0) {
            first = s.a;
            t = 0;
        } else if (t > 1) {
            first = s.b;
            t = 1;
        } else {
            first = second = s.a+d*t;
            return 0;
        }
    }
    Vector3 offset = PlaneOffset(p,first);
    second = first-offset;
    return Xzy(offset,offset);
}

bool Intersects(const Capsule& capsule, const Triangle& tri, Vector3 normal) { // 0xb8a9f0
    Vector3 p,q;
    float d = ClosestSegmentTriangle(capsule.Endpoints(),tri,normal,p,q);
    return capsule.radius*capsule.radius > d;
}

bool Intersects(const Capsule& a, const Capsule& b) { // 0xb8aa90
    // The second capsule supplies the unclamped parameter at 0xb8d390.
    Vector3 p,q;
    float r,t;
    float d = ClosestLineSegment(b.Endpoints(),a.Endpoints(),p,q,r,t);
    float radius = a.radius+b.radius;
    return radius*radius >= d;
}

} // namespace gpg::collision
