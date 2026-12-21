#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../float_fixture.h"
using namespace gpg;
static Quaternion Rotation(Vector3 d) {
    Quaternion q;
    Call(0xb91960,{P(&d),0,P(&q)});
    return q;
}
static Matrix4 Compose(Quaternion q, Vector3 p) {
    Matrix4 m;
    Call(0xb90100,{P(&q),0,P(&m),0,P(&p)});
    return m;
}
static Vector3 Forward(const Matrix4& m) {
    Vector3 d;
    Call(0xb90130,{P(&d),P(&m)});
    return d;
}
static Matrix4 Facing(Vector3 d) {
    Matrix4 m;
    Call(0xb90170,{P(&d)},{P(&m)});
    return m;
}
static Matrix4 Facing(Vector3 d, Vector3 p) {
    Matrix4 m;
    Call(0xb902c0,{P(&d),0,0,0,P(&m),P(&p)});
    return m;
}
static void Extract(const Matrix4& m, Quaternion& q, Vector3& p) {
    Call(0xb90050,{0,P(&q),P(&m),0,P(&p)});
}
static void Extract(const Matrix4& m, Vector3& d, Vector3& p) {
    Call(0xb90240,{0,P(&p),P(&d)},{P(&m)});
}
static void Transform(const Matrix4& m, const Vector4& v, Vector4& out) {
    Call(0xb90300,{P(&v),0,P(&out)},{P(&m)});
}
static void Point(const Matrix4& m, const Vector3& v, Vector4& out) {
    Call(0xb903f0,{0,P(&v),P(&out)},{P(&m)});
}
static void Transform3(const Matrix4& m, const Vector3& v, Vector3& out, int mode) {
    if (!mode) Call(0xb904c0,{0,P(&v),P(&out)},{P(&m)});
    else Call(mode == 1 ? 0xb90560 : 0xb905f0,{P(&v),0,P(&out)},{P(&m)});
}
#include "../transform_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 12000);
}
