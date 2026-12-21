#include "gpg/Collision.h"
#include <cmath>
#include <initializer_list>

namespace gpg::collision {

bool Contains(const AxisAlignedBox& outer, const AxisAlignedBox& inner) { // 0xb873c0
    for (int i : {0,2,1})
        if (outer.low[i] > inner.low[i] || inner.high[i] > outer.high[i]) return false;
    return true;
}

float ClosestPoint(const AxisAlignedBox& box, const Vector3& point, Vector3& nearest) { // 0xb8cdb0
    for (int i = 0; i < 3; ++i) {
        float p = point[i];
        nearest[i] = box.low[i] > p ? box.low[i] : p > box.high[i] ? box.high[i] : p;
    }
    Vector3 d = nearest-point;
    return d.x*d.x + d.z*d.z + d.y*d.y;
}

bool Intersects(const AxisAlignedBox& box, const Sphere& s) { // 0xb87910
    Vector3 nearest;
    return s.radius*s.radius > ClosestPoint(box,s.center,nearest);
}

bool Intersects(const AxisAlignedBox& box, const Plane& p) { // 0xb88250
    Vector3 c = box.Center(), e = box.high-c;
    double x = p.normal.x, y = p.normal.y, z = p.normal.z;
    double separation = std::abs((y*c.y + z*c.z + x*c.x)-p.distance);
    return std::abs(x)*e.x + std::abs(y)*e.y + std::abs(z)*e.z >= separation;
}

namespace {
// Both routines use the same 15 separating axes. x87 carries some projections
// in registers and rounds others via float stack slots. Even the summation
// order varies between the unrolled axis tests, especially at 0xb891e4.
template<bool BothRotated>
bool Overlap(Vector3 a, Vector3 b, Vector3 offset, const Matrix3& axes) {
    const double x = offset.x, y = offset.y, z = offset.z;
    double r[3][3], q[3][3];
    for (int i = 0; i < 3; ++i) {
        double padded[3];
        for (int j = 0; j < 3; ++j) {
            r[i][j] = axes.row[i][j];
            padded[j] = std::abs(r[i][j]) + 1.e-5f;
            q[i][j] = float(padded[j]);
        }
        double by = BothRotated && i == 2 ? q[i][1] : padded[1];
        double radius = padded[0]*b.x + by*b.y + q[i][2]*b.z + a[i];
        if (std::abs(offset[i]) > radius) return false;
    }
    for (int j = 0; j < 3; ++j) {
        double px = r[0][j]*x, py = r[1][j]*y, pz = r[2][j]*z;
        double ax = q[0][j]*a.x, ay = q[1][j]*a.y, az = q[2][j]*a.z;
        double d = BothRotated ? pz+py+px : py+px+pz;
        double rad = BothRotated ? (j == 2 ? ax+az+ay : ay+ax+az) : az+ay+ax;
        if (std::abs(d) > rad+b[j]) return false;
    }
    for (int j = 0; j < 3; ++j) {
        int lo = j == 0 ? 1 : 0;
        int hi = j == 2 ? 1 : 2;
        double bx = b[lo]*q[0][hi], cx = b[hi]*q[0][lo];
        double by = b[lo]*q[1][hi], cy = b[hi]*q[1][lo];
        double bz = b[lo]*q[2][hi], cz = b[hi]*q[2][lo];
        double x0 = q[1][j]*a.z, x1 = q[2][j]*a.y;
        double y0 = q[0][j]*a.z, y1 = q[2][j]*a.x;
        double z0 = q[1][j]*a.x, z1 = q[0][j]*a.y;
        double rx,ry,rz;
        if constexpr (BothRotated) {
            rx = j == 2 ? bx+cx+x0+x1 : bx+cx+x1+x0;
            ry = j == 2 ? by+cy+y1+y0 : cy+y1+by+y0;
            rz = j == 2 ? z1+bz+z0+cz : z1+z0+bz+cz;
        } else {
            rx = j == 2 ? bx+cx+x1+x0 : bx+cx+x0+x1;
            ry = j == 2 ? by+cy+y1+y0 : by+cy+y0+y1;
            rz = bz+cz+z0+z1;
        }
        if (std::abs(r[1][j]*z-r[2][j]*y) > rx ||
            std::abs(r[2][j]*x-r[0][j]*z) > ry ||
            std::abs(r[0][j]*y-r[1][j]*x) > rz) return false;
    }
    return true;
}
} // namespace

bool Intersects(const AxisAlignedBox& a, const OrientedBox& b) { // 0xb87410
    return Overlap<false>((a.high-a.low)*0.5f,b.extent,b.center-a.Center(),b.axes);
}

bool Intersects(const OrientedBox& a, const OrientedBox& b) { // 0xb88dd0
    Vector3 d = b.center-a.center;
    Matrix3 transpose{{a.axes.Column(0),a.axes.Column(1),a.axes.Column(2)}};
    Vector3 offset;
    for (int i = 0; i < 3; ++i) {
        auto v = transpose.row[i];
        offset[i] = d.z*v.z + d.y*v.y + d.x*v.x;
    }
    return Overlap<true>(a.extent,b.extent,offset,transpose*b.axes);
}

} // namespace gpg::collision
