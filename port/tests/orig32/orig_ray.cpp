#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
using floats::Bits;
static bool LineTriangle(const Triangle& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8ac20,{0,P(&a.a),P(&a.c),0,P(&a.b),P(&p)},{P(&d),P(&t)}) & 255;
}
static bool RayTriangle(const Triangle& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8bc60,{0,P(&a.a),P(&a.c),0,P(&a.b),P(&p)},{P(&d),P(&t)}) & 255;
}
static bool LinePlane(const Plane& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8ab80,{P(&a.normal),P(&d),0,0,P(&t)},{P(&p),Bits(a.distance)}) & 255;
}
static bool RayPlane(const Plane& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8bbb0,{P(&a.normal),P(&d),0,0,P(&t)},{P(&p),Bits(a.distance)}) & 255;
}
static bool RaySphere(const Sphere& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8bad0,{P(&a.center),P(&d)},{P(&p),Bits(a.radius),P(&t)}) & 255;
}
static bool RayBox(const OrientedBox& a, Vector3 p, Vector3 d, float& t) {
    return Call(0xb8b910,{P(&a.axes),0,P(&a.center)},{P(&p),P(&d),P(&a.extent),P(&t)}) & 255;
}
static bool SweepSphere(const Sphere& s, Vector3 v, float scale, const Plane& p, float& t, Vector3& q) {
    return Call(0xb8c4b0,{0,P(&s.center),P(&p.normal),0,P(&q),P(&v)},
                {Bits(s.radius),Bits(scale),Bits(p.distance),P(&t)}) & 255;
}
#include "../ray_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
