#pragma once
#include "Geometry.h"

namespace gpg {

struct Plane { Vector3 normal; float distance; };
struct Segment { Vector3 a, b; };
struct Capsule {
    Vector3 origin, direction;
    float radius, length;
    Segment Endpoints() const { return {origin,origin + direction*length}; }
};
struct Triangle { Vector3 a, b, c; };
struct Cone { Vector3 apex, axis; float cosine; };

namespace collision {
bool Contains(const AxisAlignedBox& outer, const AxisAlignedBox& inner);
bool Intersects(const AxisAlignedBox& box, const Sphere& s);
bool Intersects(const AxisAlignedBox& box, const Plane& p);
bool Intersects(const AxisAlignedBox& box, const Cone& cone);
bool Intersects(const AxisAlignedBox& box, const Cone& cone, float range);
bool Intersects(const AxisAlignedBox& box, const Capsule& c);
// On a miss, entry still holds the last lower bound computed before rejection.
bool RayBox(const AxisAlignedBox& box, Vector3 origin, Vector3 direction, float& entry);
bool RayBoxInverse(const AxisAlignedBox& box, Vector3 origin, Vector3 inverse, float& entry);
bool Intersects(const AxisAlignedBox& a, const OrientedBox& b);
bool Intersects(const OrientedBox& a, const OrientedBox& b);
bool Intersects(const OrientedBox& box, const Triangle& tri, Vector3 normal);

bool RayBox(const OrientedBox& box, Vector3 origin, Vector3 direction, float& t);
bool LinePlane(const Plane& plane, Vector3 origin, Vector3 direction, float& t);
bool RayPlane(const Plane& plane, Vector3 origin, Vector3 direction, float& t);
bool LineTriangle(const Triangle& tri, Vector3 origin, Vector3 direction, float& t);
bool RayTriangle(const Triangle& tri, Vector3 origin, Vector3 direction, float& t);
bool RaySphere(const Sphere& sphere, Vector3 origin, Vector3 direction, float& t);
bool SweepSphere(const Sphere& sphere, Vector3 velocity, float scale, const Plane& plane,
                 float& t, Vector3& contact);

float ClosestPoint(const AxisAlignedBox& box, const Vector3& p, Vector3& nearest);
float ClosestPoint(const OrientedBox& box, const Vector3& p, Vector3& nearest);
bool Intersects(const OrientedBox& box, const Sphere& sphere);
bool Intersects(const OrientedBox& box, const Cone& cone);
bool Intersects(const OrientedBox& box, const Cone& cone, float range);
bool Intersects(const OrientedBox& box, const Capsule& c);
bool Intersects(const OrientedBox& box, const Plane& plane);

float ClosestPoint(const Triangle& tri, const Vector3& p, Vector3& nearest);
float ClosestPoint(const Sphere& sphere, const Vector3& p, Vector3& nearest);
bool Intersects(const Sphere& sphere, const Triangle& tri);
bool Intersects(const Sphere& a, const Sphere& b);
bool Intersects(const Sphere& sphere, const Cone& cone, float sine);
bool Intersects(const Sphere& sphere, const Cone& cone, float sine, float range);
bool Intersects(const Sphere& sphere, const Capsule& capsule);
bool Intersects(const Sphere& sphere, const Plane& plane);

bool Intersects(const Cone& cone, const Triangle& tri, Vector3 normal);
bool Intersects(const Cone& cone, float sine, const Capsule& capsule);
bool Intersects(const Cone& cone, float sine, float range, const Capsule& capsule);

float ClosestPoint(const Plane& plane, Vector3 p, Vector3& nearest);
float ClosestLines(Vector3 origin, Vector3 dir, Segment edge, Vector3& first, Vector3& second,
                   float& t, float& u);
float ClosestSegmentTriangle(Segment s, const Triangle& tri, Vector3 normal,
                             Vector3& first, Vector3& second);
float ClosestSegmentPlane(Segment s, const Plane& p, Vector3& first, Vector3& second, float& t);
bool Intersects(const Capsule& capsule, const Triangle& tri, Vector3 normal);
bool Intersects(const Capsule& a, const Capsule& b);

float ClosestPoint(Segment s, Vector3 p, Vector3& nearest, float& t);
float ClosestLineSegment(Segment line, Segment s, Vector3& first, Vector3& second, float& r, float& t);
bool Contains(const Capsule& c, Vector3 p);
bool Intersects(Segment s, const Triangle& tri);
bool Intersects(Segment s, const AxisAlignedBox& box);
bool Intersects(Segment s, const OrientedBox& box);
bool Intersects(Segment s, const Sphere& sphere);
bool Intersects(Segment s, const Cone& cone);
bool Intersects(Segment s, const Cone& cone, float range);
bool IntersectsLine(Segment line, const Capsule& c);

// 0xb85550 tests just two signed inequalities, with a separate plane check.
bool InVertexRegion(const Triangle& tri, Vector3 normal, Vector3 p);
bool Contains(const AxisAlignedBox& box, Vector3 p); // 0xb85700
bool Contains(const OrientedBox& box, Vector3 p);    // 0xb85750
bool Contains(const Sphere& sphere, Vector3 p);      // 0xb85820
bool Contains(const Cone& cone, Vector3 p);          // 0xb85880
bool Contains(const Cone& cone, Vector3 p, float range); // 0xb85910
}
} // namespace gpg
