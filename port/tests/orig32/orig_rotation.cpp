#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../float_fixture.h"
using namespace gpg;
using floats::Bits;
static Matrix3 ToMatrix(Quaternion q) {
    Matrix3 out;
    Call(0xb91a90,{P(&q),P(&out)});
    return out;
}
static Matrix4 ToMatrix4(Quaternion q) {
    Matrix4 out;
    Call(0xb8ff80,{P(&q),0,P(&out)});
    return out;
}
static Quaternion FromMatrix(const Matrix3& m) {
    Quaternion q;
    Call(0xb91c10,{P(&m),P(&q)});
    return q;
}
static Quaternion FromMatrix4(const Matrix4& m) {
    Quaternion q;
    Call(0xb8ff10,{P(&m),P(&q)});
    return q;
}
static Quaternion FromEuler(Vector3 angles) {
    Quaternion q;
    Regs r{0,0,P(&q)};
    r.xmm1 = Bits(angles.x);
    Call(0xb91e70,r,{Bits(angles.y),Bits(angles.z)});
    return q;
}
static Vector3 ToEuler(Quaternion q) {
    Vector3 out;
    Call(0xb91df0,{P(&q),0,P(&out.z),0,P(&out.y),P(&out.x)});
    return out;
}
static Quaternion AxisAngle(Vector3 axis, float t) {
    Quaternion q;
    Call(0xb91fa0,{0,0,P(&q),0,P(&axis),0,Bits(t)});
    return q;
}
static Vector3 Forward(Quaternion q) {
    Vector3 out;
    Call(0xb92010,{P(&q),P(&out)});
    return out;
}
static Quaternion Conjugate(Quaternion q) {
    Quaternion out;
    Call(0xb92140,{P(&q),P(&out)});
    return out;
}
static Quaternion Slerp(Quaternion a, Quaternion b, float t) {
    Quaternion out;
    Call(0xb92250,{P(&b),P(&a)},{P(&out),Bits(t)});
    return out;
}
static Matrix3 Interpolate(const Matrix3& a, const Matrix3& b, float t) {
    Matrix3 out;
    Call(0xb8feb0,{P(&a),P(&out)},{P(&b),Bits(t)});
    return out;
}
static Vector3 Blend(Vector3 a, Vector3 b, float t) {
    Vector3 out;
    Call(0xb925d0,{0,P(&b),P(&a),0,P(&out)},{Bits(t)});
    return out;
}
static Vector3 BlendInPlace(Vector3 a, Vector3 b, float t) {
    Call(0xb926c0,{0,P(&a),P(&b)},{Bits(t)});
    return a;
}
#include "../rotation_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 30000);
}
