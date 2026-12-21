#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static bool RayBox(const AxisAlignedBox& b, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8b4a0,{P(&t),0,P(&b.low),0,P(&p),P(&b.high)},{P(&d)}) & 255;
}
static bool RayBoxInverse(const AxisAlignedBox& b, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8b6f0,{P(&b.low),P(&p),0,0,P(&t),P(&d)},{P(&b.high)}) & 255;
}
static bool Intersects(const AxisAlignedBox& b, const Cone& c) {
    Regs r;
    r.xmm5 = floats::Bits(c.cosine);
    return Call(0xb879b0,r,{P(&b.low),P(&b.high),P(&c.apex),P(&c.axis)}) & 255;
}
static bool Intersects(const AxisAlignedBox& b, const Cone& c, float range) {
    return Call(0xb87e20,{P(&c.apex),0,P(&b.high),0,P(&c.axis)},
                {P(&b.low),floats::Bits(c.cosine),floats::Bits(range)}) & 255;
}
static bool Intersects(const AxisAlignedBox& b, const Capsule& c) {
    return Call(0xb87ed0,{P(&b.high),P(&b.low)},
                {P(&c.origin),P(&c.direction),floats::Bits(c.radius),floats::Bits(c.length)}) & 255;
}
#include "../boxquery_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
