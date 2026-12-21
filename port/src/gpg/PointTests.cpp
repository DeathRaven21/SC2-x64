#include "gpg/Collision.h"

namespace gpg {

Matrix3 Matrix3::operator*(const Matrix3& right) const { // 0xb853a0
    Matrix3 out;
    for (int i = 0; i < 3; ++i) {
        auto v = row[i];
        for (int j = 0; j < 3; ++j) {
            auto u = right.Column(j);
            // These two components put the z product first in the SSE sum.
            out.row[i][j] = i+j == 3 ? v.z*u.z + v.x*u.x + v.y*u.y : v.Dot(u);
        }
    }
    return out;
}

namespace collision {

bool InVertexRegion(const Triangle& tri, Vector3 normal, Vector3 p) {
    Vector3 d = p-tri.a;
    float height = normal.y*d.y + normal.z*d.z + normal.x*d.x;
    if (!(height >= -1.e-5f && height <= 1.e-5f)) return false;
    Vector3 u = tri.b-tri.a, v = tri.c-tri.a;
    float ud = u.x*d.x + u.z*d.z + u.y*d.y;
    float vd = v.Dot(d);
    float vu = v.x*u.x + v.z*u.z + v.y*u.y;
    float vv = v.z*v.z + v.y*v.y + v.x*v.x;
    float uu = u.x*u.x + u.z*u.z + u.y*u.y;
    return !(vu*vd - vv*ud < -1.e-5f || vu*ud - uu*vd < -1.e-5f);
}

bool Contains(const AxisAlignedBox& b, Vector3 p) {
    for (int i = 0; i < 3; ++i)
        if (b.low[i] > p[i] || p[i] > b.high[i]) return false;
    return true;
}

bool Contains(const OrientedBox& b, Vector3 p) {
    Vector3 d = p-b.center;
    for (int i = 0; i < 3; ++i) {
        auto a = b.axes.Column(i);
        float t = a.z*d.z + a.y*d.y + a.x*d.x;
        if (t > b.extent[i] || -b.extent[i] > t) return false;
    }
    return true;
}

bool Contains(const Sphere& s, Vector3 p) {
    auto d = s.center-p;
    return s.radius*s.radius >= d.x*d.x + d.z*d.z + d.y*d.y;
}

static bool InsideAngle(const Cone& c, Vector3 d, float squared) {
    float t = c.axis.y*d.y + c.axis.z*d.z + c.axis.x*d.x;
    return t >= 0 && t*t - squared*(c.cosine*c.cosine) >= 0;
}
bool Contains(const Cone& c, Vector3 p) {
    Vector3 d = p-c.apex;
    return InsideAngle(c,d,d.Dot(d));
}
bool Contains(const Cone& c, Vector3 p, float range) {
    Vector3 d = p-c.apex;
    float squared = d.Dot(d);
    return range*range >= squared && InsideAngle(c,d,squared);
}

} // namespace collision
} // namespace gpg
