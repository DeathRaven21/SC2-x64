#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../float_fixture.h"
using namespace gpg;
static void Scale(Vector3& v, float s) { Call(0xb83d10,{P(&v),0,0,0,0,0,floats::Bits(s)}); }
static void Normalize(Quaternion& out, const Quaternion& v) { Call(0xb84170,{P(&v),P(&out)}); }
static void Merge(Sphere& a, const Sphere& b) { Call(0xb842f0,{P(&b),P(&a)}); }
static void Grow(Sphere& a, const Sphere& b) { Call(0xb84410,{P(&b),P(&a)}); }
static void Center(Vector3& v, const AxisAlignedBox& box) { Call(0xb84520,{P(&v),P(&box)}); }
static void Corners(Vector3* v, const AxisAlignedBox& box) { Call(0xb84450,{P(v),P(&box)}); }
static void Merge(AxisAlignedBox& a, const AxisAlignedBox& b) { Call(0xb84560,{P(&a),P(&b)}); }
static void Corners(Vector3* v, const OrientedBox& box) { Call(0xb845f0,{P(&box),P(v)}); }
#include "../geometry_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 10000);
}
