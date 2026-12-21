#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../float_fixture.h"
using namespace gpg;
static bool Identity(const Matrix3& m, float tol) {
    Regs r{P(&m)}; r.xmm2 = floats::Bits(tol);
    return Call(0xb8f9f0,r) != 0;
}
static bool Orthonormal(const Matrix3& m, float tol) {
    return Call(0xb8f7b0,{0,0,P(&m)},{floats::Bits(tol)}) != 0;
}
static Matrix3 Basis(const Matrix3& m) {
    Matrix3 out;
    Call(0xb8f3c0,{0,0,0,0,P(&out),P(&m)});
    return out;
}
static void BasisInPlace(Matrix3& m) { Call(0xb8ec10,{P(&m)}); }
static void Inverse(const Matrix3& m, Matrix3& out) { Call(0xb8f540,{P(&m),P(&out)}); }
static Matrix3 Negate(const Matrix3& m) {
    Matrix3 out;
    Call(0xb8f730,{P(&out),P(&m)});
    return out;
}
static Matrix3 Add(const Matrix3& a, const Matrix3& b) {
    Matrix3 out;
    Call(0xb8faf0,{P(&b),P(&a)},{P(&out)});
    return out;
}
static Matrix3 Sub(const Matrix3& a, const Matrix3& b) {
    Matrix3 out;
    Call(0xb8fb80,{P(&b),P(&a)},{P(&out)});
    return out;
}
static Matrix3 Scale(const Matrix3& a, float factor) {
    Matrix3 out;
    Call(0xb8fda0,{P(&a),P(&out),0,0,0,0,floats::Bits(factor)});
    return out;
}
static Matrix3 Divide(const Matrix3& a, float factor) {
    Matrix3 out;
    Call(0xb8fe20,{P(&a),P(&out)},{floats::Bits(factor)});
    return out;
}
static void Multiply(const Matrix3& a, const Matrix3& b, Matrix3& out) {
    Call(0xb8fc10,{P(&b),P(&a)},{P(&out)});
}
#include "../algebra_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 15000);
}
