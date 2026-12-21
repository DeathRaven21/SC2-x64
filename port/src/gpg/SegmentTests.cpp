#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cmath>

namespace gpg::collision {
namespace {
constexpr float Eps = 1.e-5f;
float Separation(Vector3 a, Vector3 b) {
    Vector3 d = a-b;
    return Zyx(d,d);
}
}

float ClosestPoint(Segment s, Vector3 p, Vector3& nearest, float& t) { // 0xb8c630
    Vector3 u = s.b-s.a;
    t = Xzy(p-s.a,u);
    if (t <= 0) {
        nearest = s.a;
        t = 0;
    } else {
        float squared = Xzy(u,u);
        if (t >= squared) {
            nearest = s.b;
            t = 1;
        } else {
            t /= squared;
            nearest = s.a + u*t;
        }
    }
    return Separation(nearest,p);
}

// 0xb8d390. Only t is clamped, and the degenerate first line takes an
// unclamped projection onto the second. Keep both parameters observable.
float ClosestLineSegment(Segment line, Segment s, Vector3& first, Vector3& second,
                         float& r, float& t) {
    Vector3 u = line.b-line.a, v = s.b-s.a, w = line.a-s.a;
    float a = u.z*u.z + u.x*u.x + u.y*u.y;
    float b = Zyx(v,v), e = Zyx(w,v);
    if (a <= Eps) {
        r = 0;
        if (b <= Eps) {
            first = line.a;
            second = s.a;
            t = 0;
            return Separation(first,second);
        }
        t = e/b;
    } else {
        float d = Zyx(w,u);
        if (b <= Eps) {
            t = 0;
            r = -(d/a);
        } else {
            float c = Zyx(v,u), det = b*a - c*c;
            r = det >= -Eps && det <= Eps ? 0 : (c*e - d*b)/det;
            t = r*c+e;
            if (t < 0) { t = 0; r = -(d/a); }
            else if (t > b) { t = 1; r = (c-d)/a; }
            else t /= b;
        }
    }
    first = line.a + u*r;
    second = s.a + v*t;
    return Separation(first,second);
}

bool Contains(const Capsule& c, Vector3 p) { // 0xb859b0
    Vector3 q;
    float t;
    return c.radius*c.radius >= ClosestPoint(c.Endpoints(),p,q,t);
}

bool Intersects(Segment s, const Triangle& tri) { // 0xb85a40
    Vector3 u = tri.b-tri.a, v = tri.c-tri.a, n = Cross(u,v);
    Vector3 d = s.b-s.a;
    float proj = Zyx(d,n);
    if (!(proj >= -Eps && proj <= Eps)) {
        Vector3 k = s.a-tri.a, m = Cross(d,k);
        float a = Zyx(m,v), b = Yzx(m,u), t = Zyx(k,n);
        if (proj > Eps) { b = -b; t = -t; }
        else { proj = -proj; a = -a; }
        return a >= 0 && b >= 0 && b+a <= proj && t >= -Eps && t <= proj+Eps;
    }

    Vector3 a = tri.a-s.a, b = tri.b-s.a, c = tri.c-s.a;
    float h = Zyx(a,n);
    if (!(h >= -Eps && h <= Eps)) return false;
    float ba = Zyx(b,a), ca = Zyx(c,a), cb = Zyx(c,b);
    if (cb*ca-Zyx(c,c)*ba > -Eps && cb*ba-Zyx(b,b)*ca > -Eps) return true;
    Vector3 k = Cross(d,n);
    float length = Zyx(d,d);
    auto edge = [&](Vector3 p,Vector3 q) {
        float x = Zyx(k,p), y = Zyx(k,q);
        if (!(x*y <= 0)) return false;
        float t = Zyx(p*y-q*x,d)/((y-x)*length);
        return t > -Eps && t < 1.00001f;
    };
    return edge(a,b) || edge(b,c) || edge(a,c);
}

bool Intersects(Segment s, const AxisAlignedBox& box) { // 0xb862c0
    Vector3 size = box.high-box.low;
    Vector3 d = s.b-s.a;
    // 0xb86304 subtracts high from low. This is also what happens with
    // the [-extent,+extent] arguments passed by the oriented-box variant.
    Vector3 m = (s.a+s.b)-(box.low-box.high);
    for (int i = 0; i < 3; ++i)
        if (std::abs(m[i]) > double(size[i]) + std::abs(d[i])) return false;
    // Only x is spilled to float after adding the tolerance.
    double ax = std::abs(d.x)+Eps;
    double ay = double(std::abs(d.y))+Eps, az = double(std::abs(d.z))+Eps;
    if (std::abs(double(d.z)*m.y-double(m.z)*d.y) > size.z*ay+az*size.y) return false;
    if (std::abs(double(m.z)*d.x-double(d.z)*m.x) > az*size.x+size.z*ax) return false;
    return !(std::abs(double(m.x)*d.y-double(m.y)*d.x) > ax*size.y+ay*size.x);
}

bool Intersects(Segment s, const OrientedBox& box) { // 0xb864b0
    Vector3 a = s.a-box.center, b = s.b-box.center;
    Segment local;
    for (int i = 0; i < 3; ++i) {
        auto axis = box.axes.Column(i);
        local.a[i] = Yzx(axis,a);
        local.b[i] = Xzy(axis,b);
    }
    return Intersects(local,AxisAlignedBox{box.extent*(-1.f),box.extent});
}

bool Intersects(Segment s, const Sphere& sphere) { // 0xb86670
    Vector3 p;
    float t;
    return sphere.radius*sphere.radius > ClosestPoint(s,sphere.center,p,t);
}

bool Intersects(Segment s, const Cone& cone) { // 0xb866b0
    Vector3 a = s.a-cone.apex;
    float u = Xzy(cone.axis,a);
    float k = cone.cosine*cone.cosine;
    float c = u*u-a.Dot(a)*k;
    if (u >= 0 && c >= 0) return true;
    Vector3 d = s.b-s.a;
    Vector3 b = d+a;
    float v = Xzy(cone.axis,b);
    if (v >= 0 && v*v-Zyx(b,b)*k >= 0) return true;
    return ConeEdge(u,v,Xzy(d,d),d.Dot(a),c,k);
}

bool Intersects(Segment s, const Cone& cone, float range) { // 0xb869d0
    return Intersects(s,Sphere{cone.apex,range}) && Intersects(s,cone);
}

bool IntersectsLine(Segment line, const Capsule& c) { // 0xb86a40
    Vector3 first, second;
    float r, t;
    return c.radius*c.radius > ClosestLineSegment(line,c.Endpoints(),first,second,r,t);
}

} // namespace gpg::collision
