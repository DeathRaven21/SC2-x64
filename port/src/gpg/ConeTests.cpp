#include "gpg/Collision.h"
#include "CollisionMath.h"

namespace gpg::collision {

bool Intersects(const Cone& cone, const Triangle& t, Vector3 normal) { // 0xb89c80
    float k = cone.cosine*cone.cosine;
    Vector3 a = t.a-cone.apex, ab = t.b-t.a, ac = t.c-t.a;
    Vector3 b = ab+a, c = ac+a;
    float u = Xzy(cone.axis,a), v = Zyx(cone.axis,b), w = Zyx(cone.axis,c);
    float ca = u*u-a.Dot(a)*k, cb = v*v-Zyx(b,b)*k;
    if (u >= 0 && ca >= 0) return true;
    if (v >= 0 && cb >= 0) return true;
    if (w >= 0 && w*w-Zyx(c,c)*k >= 0) return true;
    if (!(u >= 0 || v >= 0 || w >= 0)) return false;

    // Each of the three unrolled edge tests has its own product order.
    if (ConeEdge(u,v,Xzy(ab,ab),Xzy(ab,a),ca,k)) return true;
    if (ConeEdge(u,w,Zyx(ac,ac),Yzx(ac,a),ca,k)) return true;
    Vector3 bc = ac-ab;
    if (ConeEdge(v,w,Zyx(bc,bc),Zyx(bc,b),cb,k)) return true;

    float denom = cone.axis.Dot(normal);
    Vector3 scaled = cone.axis*a.Dot(normal)-a*denom;
    Vector3 n = Cross(normal,scaled);
    float first = Zyx(n,ab), second = Zyx(n,ac);
    if (denom < 0) return first >= 0 && second <= 0 && second-first >= denom;
    return first <= 0 && second >= 0 && denom >= second-first;
}

bool Intersects(const Cone& cone, float sine, const Capsule& c) { // 0xb8a5e0
    Segment s = c.Endpoints();
    float shift = c.radius/sine;
    Cone expanded{cone.apex-cone.axis*shift,cone.axis,cone.cosine};
    if (!Intersects(s,expanded)) return false;
    // Preserve the two divisions even when the radius is zero.
    Cone reverse{cone.apex,cone.axis*(-1.f),c.radius/shift};
    if (!Intersects(s,reverse)) return true;
    Vector3 nearest;
    float t;
    return c.radius*c.radius > ClosestPoint(s,cone.apex,nearest,t);
}

bool Intersects(const Cone& cone, float sine, float range, const Capsule& c) { // 0xb8a900
    return Intersects(Sphere{cone.apex,range},c) && Intersects(cone,sine,c);
}

} // namespace gpg::collision
