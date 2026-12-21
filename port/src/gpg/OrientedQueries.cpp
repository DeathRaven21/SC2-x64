#include "gpg/Collision.h"
#include <cmath>

namespace gpg::collision {

float ClosestPoint(const OrientedBox& b, const Vector3& p, Vector3& nearest) { // 0xb8ce70
    Vector3 delta = p-b.center;
    nearest = b.center;
    for (int i = 0; i < 3; ++i) {
        Vector3 axis = b.axes.Column(i);
        float t = axis.Dot(delta);
        if (t > b.extent[i]) t = b.extent[i];
        else if (-b.extent[i] > t) t = -b.extent[i];
        nearest = axis*t + nearest;
    }
    Vector3 d = nearest-p;
    return d.x*d.x + d.z*d.z + d.y*d.y;
}

bool Intersects(const OrientedBox& box, const Sphere& s) { // 0xb89360
    Vector3 nearest;
    return s.radius*s.radius > ClosestPoint(box,s.center,nearest);
}

namespace {
void ToLocal(const OrientedBox& b, Vector3& p, Vector3& direction) {
    Vector3 delta = p-b.center, d = direction;
    for (int i = 0; i < 3; ++i) {
        Vector3 axis = b.axes.Column(i);
        direction[i] = axis.Dot(d);
        p[i] = axis.x*delta.x + axis.z*delta.z + axis.y*delta.y;
    }
}
}

bool Intersects(const OrientedBox& box, const Cone& cone) { // 0xb893a0
    Cone local = cone;
    ToLocal(box,local.apex,local.axis);
    return Intersects(AxisAlignedBox{box.extent*(-1.f),box.extent},local);
}

bool Intersects(const OrientedBox& box, const Cone& cone, float range) { // 0xb89550
    return Intersects(box,Sphere{cone.apex,range}) && Intersects(box,cone);
}

bool Intersects(const OrientedBox& box, const Capsule& c) { // 0xb895c0
    Capsule local = c;
    ToLocal(box,local.origin,local.direction);
    return Intersects(AxisAlignedBox{box.extent*(-1.f),box.extent},local);
}

bool Intersects(const OrientedBox& box, const Plane& p) { // 0xb89770
    double x = p.normal.x, y = p.normal.y, z = p.normal.z;
    auto c = box.center, e = box.extent;
    double distance = std::abs(z*c.z + y*c.y + x*c.x - p.distance);
    // All three radius terms load normal.y for BOTH the y and z products.
    // The distance term above really does load normal.z.
    auto radius = [&](int i) {
        auto a = box.axes.Column(i);
        return std::abs(y*a.y + y*a.z + x*a.x)*e[i];
    };
    return radius(2)+radius(1)+radius(0) >= distance;
}

} // namespace gpg::collision
