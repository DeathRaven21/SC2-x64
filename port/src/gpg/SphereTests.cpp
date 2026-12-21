#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cmath>

namespace gpg::collision {

float ClosestPoint(const Triangle& t, const Vector3& p, Vector3& nearest) { // 0xb8c780
    // A, B, AB and C return through 0xb8c89a. The remaining regions
    // return through 0xb8cc6c, which adds squared distances in x,z,y order.
    auto result = [&](Vector3 point, bool early) {
        nearest = point;
        auto d = nearest-p;
        return early ? Zyx(d,d) : Xzy(d,d);
    };
    Vector3 ab = t.b-t.a, ac = t.c-t.a;
    float d1 = Zyx(p-t.a,ab), d2 = Zyx(p-t.a,ac);
    if (d1 <= 0 && d2 <= 0) return result(t.a,true);

    float d3 = Zyx(p-t.b,ab), d4 = Zyx(p-t.b,ac);
    if (d3 >= 0 && d3 >= d4) return result(t.b,true);
    float vc = d4*d1-d3*d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0)
        return result(t.a+ab*(d1/(d1-d3)),true);

    float d5 = Zyx(p-t.c,ab), d6 = Zyx(p-t.c,ac);
    if (d6 >= 0 && d6 >= d5) return result(t.c,true);
    float vb = d5*d2-d6*d1;
    if (vb <= 0 && d2 >= 0 && d6 <= 0)
        return result(t.a+ac*(d2/(d2-d6)),false);

    float va = d6*d3-d5*d4;
    if (va <= 0 && d4-d3 >= 0 && d5-d6 >= 0)
        return result(t.b+(t.c-t.b)*((d4-d3)/((d5-d6)+(d4-d3))),false);

    float scale = 1.f/(va+vb+vc);
    return result(t.a+ab*(scale*vb)+ac*(scale*vc),false);
}

float ClosestPoint(const Sphere& s, const Vector3& p, Vector3& nearest) { // 0xb8ccc0
    Vector3 d = p-s.center;
    float squared = Xzy(d,d);
    if (s.radius*s.radius > squared) {
        nearest = p;
        return 0;
    }
    float length = float(std::sqrt(double(squared)));
    nearest = s.center+d*(s.radius/length);
    float gap = length-s.radius;
    return gap*gap;
}

bool Intersects(const Sphere& s, const Triangle& t) { // 0xb89800
    Vector3 nearest;
    return s.radius*s.radius >= ClosestPoint(t,s.center,nearest);
}

bool Intersects(const Sphere& a, const Sphere& b) { // 0xb89840
    Vector3 delta = a.center-b.center;
    float r = a.radius+b.radius;
    return r*r >= Xzy(delta,delta);
}

bool Intersects(const Sphere& s, const Cone& c, float sine) { // 0xb898a0
    Vector3 d = s.center-c.apex;
    Vector3 shifted = c.axis*(s.radius/sine)+d;
    float t = Zyx(c.axis,shifted);
    if (!(t > 0 && t*t >= Zyx(shifted,shifted)*(c.cosine*c.cosine))) return false;
    float distance = Xzy(d,d);
    float behind = -Zyx(c.axis,d);
    if (behind > 0 && behind*behind >= sine*sine*distance) return s.radius*s.radius >= distance;
    return true;
}

bool Intersects(const Sphere& s, const Cone& c, float sine, float range) { // 0xb89a10
    return Intersects(s,Sphere{c.apex,range}) && Intersects(s,c,sine);
}

bool Intersects(const Sphere& s, const Capsule& c) { // 0xb89ba0
    float radius = s.radius+c.radius, t;
    Vector3 nearest;
    return radius*radius >= ClosestPoint(c.Endpoints(),s.center,nearest,t);
}

bool Intersects(const Sphere& s, const Plane& p) { // 0xb89c30
    double x = p.normal.x, y = p.normal.y, z = p.normal.z;
    auto c = s.center;
    double numerator = y*c.y + z*c.z + x*c.x - p.distance;
    // SC2 divides by squared length even if the plane is not normalized.
    return s.radius >= std::abs(numerator/(z*z+(y*y+x*x)));
}

} // namespace gpg::collision
