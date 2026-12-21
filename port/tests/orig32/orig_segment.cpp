#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
using floats::Bits;
static float ClosestPoint(Segment s, Vector3 p, Vector3& q, float& t) {
    return floats::FromBits(CallSSE(0xb8c630,{P(&q),0,P(&s.b),0,P(&p),P(&t)}, {P(&s.a)}));
}
static float ClosestLineSegment(Segment line, Segment s, Vector3& a, Vector3& b, float& r, float& t) {
    return floats::FromBits(CallSSE(0xb8d390,{0,P(&b),P(&a)},
                             {P(&line.a),P(&line.b),P(&s.a),P(&s.b),P(&r),P(&t)}));
}
static bool Contains(const Capsule& c, Vector3 p) {
    return Call(0xb859b0,{P(&c.origin),P(&c.direction),0,0,P(&p),0,0,0,0,Bits(c.length)},
                {Bits(c.radius)}) & 255;
}
static bool Intersects(Segment s, const Triangle& t) {
    return Call(0xb85a40,{P(&t.a),0,P(&t.c),0,P(&t.b),P(&s.b)}, {P(&s.a)}) & 255;
}
static bool Intersects(Segment s, const AxisAlignedBox& box) {
    return Call(0xb862c0,{0,P(&box.high),P(&box.low),0,P(&s.a)}, {P(&s.b)}) & 255;
}
static bool Intersects(Segment s, const OrientedBox& box) {
    return Call(0xb864b0,{P(&box.axes),P(&box.extent),0,0,0,P(&s.a)}, {P(&s.b),P(&box.center)}) & 255;
}
static bool Intersects(Segment s, const Sphere& sphere) {
    return Call(0xb86670,{P(&s.a),0,P(&s.b),0,P(&sphere.center)}, {Bits(sphere.radius)}) & 255;
}
static bool Intersects(Segment s, const Cone& c) {
    return Call(0xb866b0,{P(&c.axis),P(&c.apex),0,0,P(&s.a),P(&s.b)}, {Bits(c.cosine)}) & 255;
}
static bool Intersects(Segment s, const Cone& c, float range) {
    return Call(0xb869d0,{P(&c.apex)}, {P(&s.a),P(&s.b),P(&c.axis),Bits(c.cosine),Bits(range)}) & 255;
}
static bool IntersectsLine(Segment line, const Capsule& c) {
    return Call(0xb86a40,{P(&c.origin),P(&c.direction),0,0,0,0,0,0,0,Bits(c.length)},
                {P(&line.a),P(&line.b),Bits(c.radius)}) & 255;
}
#include "../segment_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 30000);
}
