#include "gpg/Geometry.h"
#include "float_fixture.h"
using namespace gpg;
#include <initializer_list>
static void TestSinCos(float x, float& s, float& c) { SinCos(x,s,c); }
static float TestReciprocal(float v) { return Reciprocal(v); }
static bool TestGreaterEqual(float a, float b) { return GreaterEqual(a,b); }
static bool TestNearOne(float a, float b) { return NearOne(a,b); }
static void Normalize(Vector3 a, Vector3& out) { a.Normalize(out); }
static void NormalizeInPlace(Vector3& a) { a.Normalize(a); }
static float Dot(Vector3 a, Vector3 b) { return a.DotReverse(b); }
static auto Columns = Matrix3::FromColumns;
static auto Diagonal = Matrix3::Diagonal;
static auto AxisAngle = Matrix3::FromAxisAngle;
static auto Direction = Matrix3::FromDirection;
static void Scale(Matrix3& m, float s) { m *= s; }
static void Scale(Matrix4& m, float s) { m *= s; }
static void Transform(const Matrix3& m, const Vector3& v, Vector3& out, bool transpose) {
    if (transpose) m.TransformTranspose(v,out);
    else m.Transform(v,out);
}
static void Transpose(const Matrix3& m, Matrix3& out) { m.Transpose(out); }
static float Determinant(const Matrix3& m) { return m.Determinant(); }
static auto Expand = Matrix4::FromMatrix3;
static Matrix3 Upper(const Matrix4& m) { return m.Upper3(); }
#include "matrix_script.inc"
int main(int argc, char** argv) {
    auto zero = Matrix3::FromDirection({});
    if (zero.row[0].x != 1 || zero.row[1].y != 0 || zero.row[2].z != 0) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 12000);
}
