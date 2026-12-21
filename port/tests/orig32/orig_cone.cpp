#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
using floats::Bits;
static bool Intersects(const Cone& c, const Triangle& t, Vector3 normal) {
    return Call(0xb89c80,{0,P(&t.a),P(&c.apex),0,P(&c.axis),P(&t.b)},
                {Bits(c.cosine),P(&t.c),P(&normal)}) & 255;
}
static bool Intersects(const Cone& c, float sine, const Capsule& a) {
    return Call(0xb8a5e0,{P(&c.axis),P(&a.direction)},
                {P(&c.apex),Bits(c.cosine),Bits(sine),P(&a.origin),Bits(a.radius),Bits(a.length)}) & 255;
}
static bool Intersects(const Cone& c, float sine, float range, const Capsule& a) {
    return Call(0xb8a900,{P(&c.apex),0,0,0,0,0,Bits(range)},
                {P(&c.axis),Bits(c.cosine),Bits(sine),P(&a.origin),P(&a.direction),Bits(a.radius),Bits(a.length)}) & 255;
}
#include "../cone_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
