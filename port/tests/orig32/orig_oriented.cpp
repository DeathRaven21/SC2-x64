#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static float ClosestPoint(const AxisAlignedBox& b, const Vector3& p, Vector3& q) {
    return floats::FromBits(CallSSE(0xb8cdb0,{P(&q),0,P(&b.low),0,P(&b.high)},{P(&p)}));
}
static float ClosestPoint(const OrientedBox& b, const Vector3& p, Vector3& q) {
    return floats::FromBits(CallSSE(0xb8ce70,{P(&q),P(&b.axes),0,0,P(&p),P(&b.extent)},{P(&b.center)}));
}
static bool Intersects(const OrientedBox& b, const Sphere& s) {
    return Call(0xb89360,{P(&b.center),P(&b.axes),0,0,P(&s.center),P(&b.extent)},{floats::Bits(s.radius)}) & 255;
}
static bool Intersects(const OrientedBox& b, const Cone& c) {
    return Call(0xb893a0,{0,P(&c.axis),P(&b.extent),0,P(&c.apex),P(&b.center)},
                {P(&b.axes),floats::Bits(c.cosine)}) & 255;
}
static bool Intersects(const OrientedBox& b, const Cone& c, float range) {
    return Call(0xb89550,{P(&c.apex),P(&b.axes)},
                {P(&b.center),P(&b.extent),P(&c.axis),floats::Bits(c.cosine),floats::Bits(range)}) & 255;
}
static bool Intersects(const OrientedBox& b, const Capsule& c) {
    return Call(0xb895c0,{P(&b.extent),0,P(&c.direction),0,P(&c.origin),P(&b.center)},
                {P(&b.axes),floats::Bits(c.radius),floats::Bits(c.length)}) & 255;
}
static bool Intersects(const OrientedBox& b, const Plane& p) {
    return Call(0xb89770,{0,P(&p.normal),P(&b.extent),0,P(&b.center)},
                {P(&b.axes),floats::Bits(p.distance)}) & 255;
}
#include "../oriented_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 30000);
}
