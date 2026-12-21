#include "gpg/Geometry.h"
#include "FloatMath.h"

namespace gpg {
namespace {
// FPATAN and FSIN produce x87 extended results. Keep those results until
// the next arithmetic operation (PC=53 in the reference runner).
long double Angle(double y, double x) {
    long double result;
    __asm__ volatile("fldl %1\n\tfldl %2\n\tfpatan\n\tfstpt %0"
                     : "=m"(result) : "m"(y), "m"(x) : "st", "st(1)");
    return result;
}

long double Sine(long double x) {
    long double result;
    __asm__ volatile("fldt %1\n\tfsin\n\tfstpt %0" : "=m"(result) : "m"(x) : "st");
    return result;
}

struct Weights { float left, right; };
bool SphericalWeights(float dot, float t, Weights& out) {
    long double theta = Angle(std::sqrt(1.-double(dot)*dot),dot);
    long double sine = Sine(theta);
    if (sine >= -1.e-5f && float(sine) <= 1.e-5f) return false;
    double inv = double(1.L/sine);
    out.left = float(double(Sine(double((1.-double(t))*theta))*inv));
    out.right = float(double(Sine(double(theta*t))*inv));
    return true;
}

Vector3 Blend(Vector3 from, Vector3 to, float t, float dot) {
    Weights weights;
    if (std::abs(dot) > .999f) weights = {1.f-t,t};
    else if (!SphericalWeights(dot,t,weights)) return from;
    return to*weights.right + from*weights.left;
}
}

Vector3 Vector3::Slerp(Vector3 from, Vector3 to, float t) { // 0xb925d0
    return Blend(from,to,t,to.x*from.x + to.z*from.z + to.y*from.y);
}

void Vector3::SlerpTo(Vector3 other, float t) { // 0xb926c0
    *this = Blend(*this,other,t,other.Dot(*this));
}

Matrix3 Quaternion::ToMatrix() const { // 0xb91a90
    float squared = LengthSquared();
    if (squared >= -1.e-5f && squared <= 1.e-5f) return Matrix3::Diagonal({1,1,1});
    float scale = 2.f/squared;
    float sx = x*scale, sy = y*scale, sz = z*scale;
    float xx = x*sx, yy = y*sy, zz = z*sz;
    float xy = x*sy, xz = x*sz, yz = y*sz;
    float wx = w*sx, wy = w*sy, wz = w*sz;
    return {{{1.f-(zz+yy),xy-wz,xz+wy},
             {xy+wz,1.f-(zz+xx),yz-wx},
             {xz-wy,yz+wx,1.f-(yy+xx)}}};
}

Quaternion Quaternion::FromMatrix(const Matrix3& matrix) { // 0xb91c10
    const auto& a = matrix.row[0];
    const auto& b = matrix.row[1];
    const auto& c = matrix.row[2];
    float trace = a.x+b.y+c.z;
    if (trace > 1.e-5f) {
        double root = std::sqrt(double(trace)+1.);
        float k = .5f/float(root);
        return {(c.y-b.z)*k,(a.z-c.x)*k,(b.x-a.y)*k,float(root*.5)};
    }
    if (a.x > b.y && a.x > c.z) {
        double root = std::sqrt(double(a.x)-b.y-c.z+1.);
        float k = .5f/float(root);
        return {float(root*.5),(b.x+a.y)*k,(c.x+a.z)*k,(c.y-b.z)*k};
    }
    if (b.y > c.z) {
        double root = std::sqrt(double(b.y)-c.z-a.x+1.);
        float k = .5f/float(root);
        return {(b.x+a.y)*k,float(root*.5),(c.y+b.z)*k,(a.z-c.x)*k};
    }
    double root = std::sqrt(double(c.z)-a.x-b.y+1.);
    float k = .5f/float(root);
    return {(c.x+a.z)*k,(c.y+b.z)*k,float(root*.5),(b.x-a.y)*k};
}

Vector3 Quaternion::ToEuler() const { // 0xb91df0
    auto m = ToMatrix();
    auto a = m.row[0], b = m.row[1], c = m.row[2];
    double length = std::sqrt(double(a.x)*a.x + double(a.y)*a.y);
    if (length > 1.e-5f)
        return {float(Angle(b.z,c.z)),float(Angle(-a.z,length)),float(Angle(a.y,a.x))};
    return {float(Angle(-c.y,b.y)),float(Angle(-a.z,length)),0};
}

Quaternion Quaternion::FromDirection(Vector3 d) { // 0xb91960
    auto zero = [](float x) { return x >= -1.e-5f && x <= 1.e-5f; };
    if (zero(d.x) && zero(d.y) && zero(d.z)) return {0,0,0,1};
    double horizontal = std::sqrt(double(d.z)*d.z + double(d.x)*d.x);
    float sy,cy,sx,cx;
    SinCos(float(Angle(d.x,d.z)*.5L),sy,cy);
    SinCos(float(Angle(d.y,horizontal)*-.5L),sx,cx);
    return {sx*cy,cx*sy,-(sx*sy),cx*cy};
}

Quaternion Quaternion::FromEuler(Vector3 angles) { // 0xb91e70
    float sx,cx,sy,cy,sz,cz;
    SinCos(angles.x*.5f,sx,cx);
    SinCos(angles.y*.5f,sy,cy);
    SinCos(angles.z*.5f,sz,cz);
    float a = cz*cy, b = sz*cy, c = cz*sy, d = sz*sy;
    return {a*sx-d*cx,b*sx+c*cx,b*cx-c*sx,d*sx-a*cx};
}

Quaternion Quaternion::FromAxisAngle(Vector3 axis, float angle) { // 0xb91fa0
    float s,c;
    SinCos(angle*.5f,s,c);
    return {axis.x*s,axis.y*s,axis.z*s,c};
}

Vector3 Quaternion::Forward() const { // 0xb92010
    // Rotate the vector at 0x152b404. Keep the zero terms and their signs.
    const Vector3 forward{0,0,1};
    float s = w*2, k = w*s-1, d = Vector3{x,y,z}.Dot(forward)*2;
    return {(y*forward.z-z*forward.y)*s + x*d + forward.x*k,
            forward.y*k + d*y + (z*forward.x-x*forward.z)*s,
            forward.z*k + d*z + (x*forward.y-y*forward.x)*s};
}

Quaternion Quaternion::NormalizedConjugate() const { // 0xb92140
    Quaternion q = *this;
    Normalize(q);
    return {-q.x,-q.y,-q.z,q.w};
}

Quaternion Quaternion::Slerp(Quaternion a, Quaternion b, float t) { // 0xb92250
    float dot = b.w*a.w + b.z*a.z + b.y*a.y + b.x*a.x;
    if (dot < 0) {
        dot = -dot;
        b = {-b.x,-b.y,-b.z,-b.w};
    }
    // No clamp at one. The zero-sine branch copies a directly.
    Weights weights;
    if (!SphericalWeights(dot,t,weights)) return a;
    float left = weights.left, right = weights.right;
    return {b.x*right+a.x*left,b.y*right+a.y*left,b.z*right+a.z*left,b.w*right+a.w*left};
}

Matrix3 Matrix3::Interpolate(const Matrix3& a, const Matrix3& b, float t) { // 0xb8feb0
    auto q = Quaternion::Slerp(Quaternion::FromMatrix(a),Quaternion::FromMatrix(b),t);
    return q.ToMatrix().Orthonormalized();
}

Quaternion Quaternion::FromMatrix(const Matrix4& m) { // 0xb8ff10
    return FromMatrix(m.Upper3());
}

Matrix4 Quaternion::ToMatrix4() const { // 0xb8ff80
    return Matrix4::FromMatrix3(ToMatrix());
}

} // namespace gpg
