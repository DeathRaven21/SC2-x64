#include "gpg/Geometry.h"
#include "float_fixture.h"
using namespace gpg;
static Matrix3 ToMatrix(Quaternion q) { return q.ToMatrix(); }
static Matrix4 ToMatrix4(Quaternion q) { return q.ToMatrix4(); }
static Quaternion FromMatrix(const Matrix3& m) { return Quaternion::FromMatrix(m); }
static Quaternion FromMatrix4(const Matrix4& m) { return Quaternion::FromMatrix(m); }
static auto FromEuler = Quaternion::FromEuler;
static Vector3 ToEuler(Quaternion q) { return q.ToEuler(); }
static auto AxisAngle = Quaternion::FromAxisAngle;
static Vector3 Forward(Quaternion q) { return q.Forward(); }
static Quaternion Conjugate(Quaternion q) { return q.NormalizedConjugate(); }
static auto Slerp = Quaternion::Slerp;
static auto Interpolate = Matrix3::Interpolate;
static Vector3 Blend(Vector3 a, Vector3 b, float t) { return Vector3::Slerp(a,b,t); }
static Vector3 BlendInPlace(Vector3 a, Vector3 b, float t) {
    a.SlerpTo(b,t);
    return a;
}
#include "rotation_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 30000); }
