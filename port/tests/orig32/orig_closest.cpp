#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
using floats::Bits;
static float ClosestPoint(const Plane& plane, Vector3 p, Vector3& nearest) {
    return floats::FromBits(CallSSE(0xb8d020,{P(&nearest),P(&plane.normal)},{P(&p),Bits(plane.distance)}));
}
static float ClosestLines(Vector3 origin, Vector3 dir, Segment edge, Vector3& a, Vector3& b,
                          float& t, float& u) {
    return floats::FromBits(CallSSE(0xb8d0f0,{P(&dir),P(&origin),0,0,P(&a),P(&b)},
                                   {P(&edge.a),P(&edge.b),P(&u),P(&t)}));
}
static float ClosestSegmentTriangle(Segment s, const Triangle& tri, Vector3 normal, Vector3& a, Vector3& b) {
    return floats::FromBits(CallSSE(0xb8d760,{P(&normal)},
                                   {P(&s.a),P(&s.b),P(&tri.a),P(&tri.b),P(&tri.c),P(&a),P(&b)}));
}
static float ClosestSegmentPlane(Segment s, const Plane& p, Vector3& a, Vector3& b, float& t) {
    return floats::FromBits(CallSSE(0xb8da30,{0,P(&a),P(&s.b),0,P(&b)},
                                   {P(&s.a),P(&p.normal),Bits(p.distance),P(&t)}));
}
static bool Intersects(const Capsule& a, const Triangle& tri, Vector3 normal) {
    return Call(0xb8a9f0,{P(&a.origin),P(&a.direction),0,0,0,0,0,0,0,Bits(a.length)},
                {Bits(a.radius),P(&tri.a),P(&tri.b),P(&tri.c),P(&normal)}) & 255;
}
static bool Intersects(const Capsule& a, const Capsule& b) {
    return Call(0xb8aa90,{P(&a.origin),0,P(&a.direction),0,P(&b.direction),0,Bits(a.radius),0,0,Bits(a.length)},
                {P(&b.origin),Bits(b.length),Bits(b.radius)}) & 255;
}
#include "../closest_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 30000);
}
