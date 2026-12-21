#include "gpg/Geometry.h"
#include "float_fixture.h"
using namespace gpg;
static auto Rotation = Quaternion::FromDirection;
static auto Compose = Matrix4::Compose;
static Vector3 Forward(const Matrix4& m) { return m.Forward(); }
static Matrix4 Facing(Vector3 d) { return Matrix4::FromDirection(d); }
static Matrix4 Facing(Vector3 d, Vector3 p) { return Matrix4::FromDirection(d,p); }
static void Extract(const Matrix4& m, Quaternion& q, Vector3& p) { m.Decompose(q,p); }
static void Extract(const Matrix4& m, Vector3& d, Vector3& p) { m.Decompose(d,p); }
static void Transform(const Matrix4& m, const Vector4& v, Vector4& out) { m.Transform(v,out); }
static void Point(const Matrix4& m, const Vector3& v, Vector4& out) { m.TransformPoint(v,out); }
static void Transform3(const Matrix4& m, const Vector3& v, Vector3& out, int mode) {
    if (!mode) m.TransformPoint(v,out);
    else if (mode == 1) m.TransformDirection(v,out);
    else m.TransformDirectionTranspose(v,out);
}
#include "transform_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 12000); }
