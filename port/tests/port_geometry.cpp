#include "gpg/Geometry.h"
#include "float_fixture.h"
using namespace gpg;
static void Scale(Vector3& v, float s) { v *= s; }
static void Normalize(Quaternion& out, const Quaternion& v) { v.Normalize(out); }
static void Merge(Sphere& a, const Sphere& b) { a.Merge(b); }
static void Grow(Sphere& a, const Sphere& b) { a.Grow(b); }
static void Center(Vector3& v, const AxisAlignedBox& box) { v = box.Center(); }
static void Corners(Vector3* v, const AxisAlignedBox& box) { box.Corners(v); }
static void Merge(AxisAlignedBox& a, const AxisAlignedBox& b) { a.Merge(b); }
static void Corners(Vector3* v, const OrientedBox& box) { box.Corners(v); }
#include "geometry_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 10000); }
