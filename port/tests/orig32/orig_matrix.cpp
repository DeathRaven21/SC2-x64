#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../float_fixture.h"
using namespace gpg;
static void TestSinCos(float f, float& s, float& c) {
    Call(0xb8e7d0,{},{floats::Bits(f),P(&s),P(&c)});
}
static float TestReciprocal(float f) {
    return floats::FromBits(CallSSE(0xb8e7f0,{},{floats::Bits(f)}));
}
static bool TestGreaterEqual(float a, float b) {
    Regs r; r.xmm0 = floats::Bits(a);
    return Call(0xb8e800,r,{floats::Bits(b)}) != 0;
}
static bool TestNearOne(float a, float b) {
    Regs r; r.xmm0 = floats::Bits(a); r.xmm1 = floats::Bits(b);
    return Call(0xb8e810,r) != 0;
}
static void Normalize(Vector3 a, Vector3& out) { Call(0xb8e890,{P(&a),P(&out)}); }
static void NormalizeInPlace(Vector3& a) { Call(0xb8e920,{P(&a)}); }
static float Dot(Vector3 a, Vector3 b) {
    return floats::FromBits(CallSSE(0xb8e940,{P(&a),P(&b)}));
}
static Matrix3 Columns(Vector3 a, Vector3 b, Vector3 c) {
    Matrix3 m;
    Call(0xb8e970,{0,P(&c),P(&b),0,P(&a)},{P(&m)});
    return m;
}
static Matrix3 Diagonal(Vector3 v) {
    Matrix3 m;
    Regs r{P(&m)}; r.xmm0 = floats::Bits(v.x); r.xmm1 = floats::Bits(v.y);
    Call(0xb8eae0,r,{floats::Bits(v.z)});
    return m;
}
static Matrix3 AxisAngle(Vector3 a, float angle) {
    Matrix3 m;
    Call(0xb8ec40,{0,0,P(&m),0,P(&a)},{floats::Bits(angle)});
    return m;
}
static Matrix3 Direction(Vector3 v) {
    Matrix3 m;
    Call(0xb8f100,{P(&v),0,0,0,P(&m)});
    return m;
}
static void Scale(Matrix3& m, float s) { Call(0xb8eb70,{P(&m),0,0,0,0,0,floats::Bits(s)}); }
static void Scale(Matrix4& m, float s) { Call(0xb8eed0,{P(&m),0,0,0,0,0,floats::Bits(s)}); }
static void Transform(const Matrix3& m, const Vector3& v, Vector3& out, bool transpose) {
    Call(transpose ? 0xb8f280 : 0xb8f1f0,{P(&v),0,P(&out)},{P(&m)});
}
static void Transpose(const Matrix3& m, Matrix3& out) { Call(0xb8f380,{P(&out),P(&m)}); }
static float Determinant(const Matrix3& m) {
    return floats::FromBits(CallSSE(0xb8f310,{P(&m)}));
}
static Matrix4 Expand(const Matrix3& m) {
    Matrix4 out;
    Call(0xb8ee60,{P(&out),P(&m)});
    return out;
}
static Matrix3 Upper(const Matrix4& m) {
    Matrix3 out;
    Call(0xb8eb30,{P(&out),P(&m)});
    return out;
}
#include "../matrix_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 12000);
}
