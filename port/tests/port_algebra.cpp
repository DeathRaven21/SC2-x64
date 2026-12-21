#include "gpg/Geometry.h"
#include "float_fixture.h"
using namespace gpg;
static bool Identity(const Matrix3& m, float tol) { return m.IsIdentity(tol); }
static bool Orthonormal(const Matrix3& m, float tol) { return m.IsOrthonormal(tol); }
static Matrix3 Basis(const Matrix3& m) { return m.Orthonormalized(); }
static void BasisInPlace(Matrix3& m) { m.Orthonormalize(); }
static void Inverse(const Matrix3& m, Matrix3& out) { m.Inverse(out); }
static Matrix3 Negate(const Matrix3& m) { return -m; }
static Matrix3 Add(const Matrix3& a, const Matrix3& b) { return a+b; }
static Matrix3 Sub(const Matrix3& a, const Matrix3& b) { return a-b; }
static Matrix3 Scale(const Matrix3& a, float factor) { return a*factor; }
static Matrix3 Divide(const Matrix3& a, float factor) { return a/factor; }
static void Multiply(const Matrix3& a, const Matrix3& b, Matrix3& out) { a.MultiplyTo(b,out); }
#include "algebra_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 15000); }
