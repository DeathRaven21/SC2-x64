#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static Matrix3 Product(const Matrix3& a, const Matrix3& b) {
    Matrix3 out;
    Call(0xb853a0, {0,P(&b),P(&a)}, {P(&out)});
    return out;
}
static bool InVertexRegion(const Triangle& t, Vector3 n, Vector3 p) {
    return Call(0xb85550,{0,P(&n),P(&p),0,P(&t.c),P(&t.b)}, {P(&t.a)}) & 255;
}
static bool Contains(const AxisAlignedBox& b, Vector3 p) {
    return Call(0xb85700,{P(&b.low),0,P(&b.high)}, {P(&p)}) & 255;
}
static bool Contains(const OrientedBox& b, Vector3 p) {
    return Call(0xb85750,{P(&b.axes),P(&b.center),0,0,P(&b.extent)}, {P(&p)}) & 255;
}
static bool Contains(const Sphere& s, Vector3 p) {
    return Call(0xb85820,{P(&p),P(&s.center)}, {floats::Bits(s.radius)}) & 255;
}
static bool Contains(const Cone& c, Vector3 p) {
    return Call(0xb85880,{P(&c.axis),P(&c.apex)}, {P(&p),floats::Bits(c.cosine)}) & 255;
}
static bool Contains(const Cone& c, Vector3 p, float r) {
    return Call(0xb85910,{P(&c.apex),0,P(&c.axis)}, {P(&p),floats::Bits(c.cosine),floats::Bits(r)}) & 255;
}
#include "../point_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 20000);
}
