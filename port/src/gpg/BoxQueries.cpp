#include "gpg/Collision.h"
#include "CollisionMath.h"
#include <cfloat>
#include <utility>

namespace gpg::collision {
namespace {
template<bool Reciprocal>
bool ClipRay(const AxisAlignedBox& box, Vector3 origin, Vector3 direction, float& entry) {
    entry = 0;
    float exit = FLT_MAX;
    for (int i = 0; i < 3; ++i) {
        float d = direction[i];
        if (d >= -1.e-5f && d <= 1.e-5f) {
            if (box.low[i] > origin[i] || origin[i] > box.high[i]) return false;
            continue;
        }
        float scale = Reciprocal ? d : 1.f/d;
        float a = (box.low[i]-origin[i])*scale;
        float b = (box.high[i]-origin[i])*scale;
        if (a > b) std::swap(a,b);
        if (a > entry) entry = a;
        if (!(b > exit)) exit = b;
        if (entry > exit) return false;
    }
    return true;
}

Vector3 Corner(const AxisAlignedBox& b, unsigned mask) {
    return {mask&1 ? b.high.x : b.low.x, mask&2 ? b.high.y : b.low.y, mask&4 ? b.high.z : b.low.z};
}
}

bool RayBox(const AxisAlignedBox& box, Vector3 origin, Vector3 direction, float& entry) { // 0xb8b4a0
    return ClipRay<false>(box,origin,direction,entry);
}

bool RayBoxInverse(const AxisAlignedBox& box, Vector3 origin, Vector3 inverse, float& entry) { // 0xb8b6f0
    return ClipRay<true>(box,origin,inverse,entry);
}

bool Intersects(const AxisAlignedBox& box, const Cone& cone) { // 0xb879b0
    Vector3 corners[8], offset[8];
    float projection[8], constant[8];
    box.Corners(corners);
    float k = cone.cosine*cone.cosine;
    unsigned front = 0;
    for (int i = 0; i < 8; ++i) {
        Vector3 a = offset[i] = corners[i]-cone.apex;
        float u = projection[i] = Zyx(a,cone.axis);
        if (u >= 0) {
            constant[i] = u*u-a.Dot(a)*k;
            if (constant[i] >= 0) return true;
            front |= 1u<<i;
        }
    }

    // Eight edges on the two z faces, then the four edges joining them.
    for (int edge = 0; edge < 12; ++edge) {
        int i = edge&7, j = edge < 8 ? (edge&4)+((edge+1)&3) : i+4;
        bool first = front & (1u<<i), second = front & (1u<<j);
        if (!first && !second) continue;
        Vector3 d = corners[j]-corners[i];
        float u = projection[i];
        if (!first) constant[i] = u*u-offset[i].Dot(offset[i])*k;
        if (ConeEdge(u,projection[j],Zyx(d,d),Zyx(offset[i],d),constant[i],k)) return true;
    }
    float entry;
    return RayBox(box,cone.apex,cone.axis,entry);
}

bool Intersects(const AxisAlignedBox& box, const Cone& cone, float range) { // 0xb87e20
    return Intersects(box,Sphere{cone.apex,range}) && Intersects(box,cone);
}

bool Intersects(const AxisAlignedBox& box, const Capsule& c) { // 0xb87ed0
    Vector3 r{c.radius,c.radius,c.radius};
    float entry;
    if (!RayBox(AxisAlignedBox{box.low-r,box.high+r},c.origin,c.direction,entry) || entry > c.length) return false;
    Vector3 p = c.origin+c.direction*entry;
    unsigned low = 0, high = 0;
    for (int i = 0; i < 3; ++i) {
        if (box.low[i] > p[i]) low |= 1u<<i;
        else if (p[i] > box.high[i]) high |= 1u<<i;
    }
    unsigned outside = low | high;
    if (!(outside & (outside-1))) return true; // inside or closest to one face
    Vector3 corner = Corner(box,high);
    auto hitsEdge = [&](unsigned mask) {
        return IntersectsLine({Corner(box,mask),corner},c);
    };
    if (outside != 7) return hitsEdge(low^7);
    return hitsEdge(high^1) || hitsEdge(high^2) || hitsEdge(high^4);
}

} // namespace gpg::collision
