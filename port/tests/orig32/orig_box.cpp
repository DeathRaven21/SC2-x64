#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static bool Contains(const AxisAlignedBox& a, const AxisAlignedBox& b) {
    return Call(0xb873c0,{P(&b.low),0,P(&b.high),0,P(&a.high)}, {P(&a.low)}) & 255;
}
static bool Intersects(const AxisAlignedBox& a, const Sphere& b) {
    return Call(0xb87910,{P(&b.center),0,P(&a.high)}, {P(&a.low),floats::Bits(b.radius)}) & 255;
}
static bool Intersects(const AxisAlignedBox& a, const Plane& b) {
    return Call(0xb88250,{P(&b.normal),P(&a.high)}, {P(&a.low),floats::Bits(b.distance)}) & 255;
}
static bool Intersects(const AxisAlignedBox& a, const OrientedBox& b) {
    return Call(0xb87410,{0,P(&b.axes),P(&b.extent),0,P(&b.center),P(&a.high)}, {P(&a.low)}) & 255;
}
static bool Intersects(const OrientedBox& a, const OrientedBox& b) {
    return Call(0xb88dd0,{P(&a.axes),P(&b.center)}, {P(&a.center),P(&a.extent),P(&b.axes),P(&b.extent)}) & 255;
}
#include "../box_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
