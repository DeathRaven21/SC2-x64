#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static float ClosestPoint(const Triangle& t, const Vector3& p, Vector3& q) {
    return floats::FromBits(CallSSE(0xb8c780,{P(&q),0,P(&t.a),0,0,P(&t.c)},{P(&p),P(&t.b)}));
}
static float ClosestPoint(const Sphere& b, const Vector3& p, Vector3& q) {
    return floats::FromBits(CallSSE(0xb8ccc0,{0,P(&q),P(&b.center)},{P(&p),floats::Bits(b.radius)}));
}
static bool Intersects(const Sphere& s, const Triangle& t) {
    return Call(0xb89800,{P(&t.b),P(&s.center),0,0,0,P(&t.c)},
                {floats::Bits(s.radius),P(&t.a)}) & 255;
}
static bool Intersects(const Sphere& a, const Sphere& b) {
    return Call(0xb89840,{P(&a.center),P(&b.center),0,0,0,0,floats::Bits(a.radius)},
                {floats::Bits(b.radius)}) & 255;
}
static bool Intersects(const Sphere& s, const Cone& c, float sine) {
    return Call(0xb898a0,{P(&c.axis),P(&c.apex)},
                {P(&s.center),floats::Bits(s.radius),floats::Bits(c.cosine),floats::Bits(sine)}) & 255;
}
static bool Intersects(const Sphere& s, const Cone& c, float sine, float range) {
    return Call(0xb89a10,{P(&c.apex),0,P(&c.axis)},
                {P(&s.center),floats::Bits(s.radius),floats::Bits(c.cosine),floats::Bits(sine),
                 floats::Bits(range)}) & 255;
}
static bool Intersects(const Sphere& s, const Capsule& c) {
    return Call(0xb89ba0,{P(&c.origin),P(&c.direction),0,0,P(&s.center),0,
                floats::Bits(s.radius),0,0,floats::Bits(c.length)},{floats::Bits(c.radius)}) & 255;
}
static bool Intersects(const Sphere& s, const Plane& p) {
    return Call(0xb89c30,{P(&p.normal),P(&s.center)},{floats::Bits(s.radius),floats::Bits(p.distance)}) & 255;
}
#include "../sphere_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 30000);
}
