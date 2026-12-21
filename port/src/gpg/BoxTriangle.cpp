#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cmath>
#include <utility>

namespace gpg::collision {
// 0xb88320. Inputs include the triangle's world-space normal. Edges and
// projections are evaluated from the three individually transformed vertices.
bool Intersects(const OrientedBox& box, const Triangle& tri, Vector3 normal) {
    auto local = [&](Vector3 p) {
        Vector3 d = p-box.center, result;
        for (int i = 0; i < 3; ++i) {
            Vector3 axis = box.axes.Column(i);
            result[i] = d.y*axis.y + d.z*axis.z + d.x*axis.x;
        }
        return result;
    };
    Vector3 v[] = {local(tri.a),local(tri.b),local(tri.c)};
    Vector3 e = box.extent;
    for (int i = 0; i < 3; ++i) {
        Vector3 a = v[i], b = v[(i+1)%3], c = v[(i+2)%3], d = b-a;
        Vector3 p = Cross(b,a), q = Cross(d,c);
        if (i == 1) std::swap(p,q);
        for (int j = 0; j < 3; ++j) {
            int k = (j+1)%3, l = (j+2)%3;
            float m = p[j], n = q[j];
            if (m > n) std::swap(m,n);
            // The x and y radii are formed in x87, z in scalar SSE.
            float radius = j == 2 ? std::abs(d[k])*e[l] + std::abs(d[l])*e[k]
                : float(double(std::abs(d[k]))*e[l] + double(std::abs(d[l]))*e[k]);
            if ((m > -n ? m : -n) > radius+1.e-5f) return false;
        }
    }
    for (int i = 0; i < 3; ++i) {
        float high = v[1][i] > v[0][i] ? v[1][i] : v[0][i];
        float low = v[1][i] > v[0][i] ? v[0][i] : v[1][i];
        if (v[2][i] > high) high = v[2][i];
        if (!(v[2][i] > low)) low = v[2][i];
        if (-e[i] > high || low > e[i]) return false;
    }
    Vector3 x = box.axes.row[0]*normal.x;
    Vector3 y = box.axes.row[1]*normal.y;
    Vector3 z = box.axes.row[2]*normal.z;
    double nx = x.x+z.x+y.x, ny = z.y+y.y+x.y, nz = y.z+x.z+z.z;
    double distance = v[0].x*nx + v[0].y*ny + v[0].z*nz;
    return e.x*std::abs(nx) + e.y*std::abs(ny) + e.z*std::abs(nz) >= std::abs(distance);
}

} // namespace gpg::collision
