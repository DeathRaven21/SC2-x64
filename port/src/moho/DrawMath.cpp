#include "DrawMath.h"
#include "SimPrecision.h"
#include "../gpg/FloatMath.h"

namespace Moho::draw {

// The drawing routines retain the x87 result until the next multiply.
long double Sine(long double angle) {
    long double result;
    __asm__ volatile("fldt %1\n\tfsin\n\tfstpt %0" : "=m"(result) : "m"(angle) : "st");
    return result;
}

long double Cosine(long double angle) {
    long double result;
    __asm__ volatile("fldt %1\n\tfcos\n\tfstpt %0" : "=m"(result) : "m"(angle) : "st");
    return result;
}

gpg::Matrix3 Matrix(bool zero) {
    return zero ? gpg::Matrix3{} : gpg::Matrix3::Diagonal({1,1,1});
}

gpg::Vector3 Cross(gpg::Vector3 a,gpg::Vector3 b) {
    return {a.y*b.z-a.z*b.y,b.x*a.z-a.x*b.z,a.x*b.y-b.x*a.y};
}

double Dot(gpg::Vector3 a,gpg::Vector3 b) {
    if (SimPrecision::Single()) return b.z*a.z+b.y*a.y+b.x*a.x;
    return double(b.z)*a.z+double(b.y)*a.y+double(b.x)*a.x;
}

double Length(gpg::Vector3 v) {
    const float squared=v.Dot(v);
    return SimPrecision::Single() ? std::sqrt(squared) : Sqrt(squared);
}

gpg::Vector3 Unit(gpg::Vector3 v) {
    double n=Length(v);
    return n>0 ? v*(1.f/float(n)) : gpg::Vector3{};
}

double Normalize(gpg::Vector3& v) {
    const double n=Length(v);
    if (n>1.e-6f) {
        v*=1.f/float(n);
        return n;
    }
    v={};
    return 0;
}

bool LimitMagnitude(gpg::Vector3& v,float max) {
    float squared=v.Dot(v);
    if (max*max>=squared) return false;
    if (SimPrecision::Single()) {
        v*=max/std::sqrt(squared);
        return true;
    }
    auto scale=max/std::sqrt(static_cast<long double>(squared));
    v={float(v.x*scale),float(v.y*scale),float(v.z*scale)};
    return true;
}

Rotation Rotation::Load(const Rotation& q) {
    return {gpg::LoadX87(q.w),gpg::LoadX87(q.x),gpg::LoadX87(q.y),gpg::LoadX87(q.z)};
}

Rotation Rotation::Between(gpg::Vector3 from,gpg::Vector3 to,gpg::Vector3 oppositeAxis) {
    Normalize(from);
    Normalize(to);
    gpg::Vector3 half{to.x+from.x,from.y+to.y,from.z+to.z};
    if (Normalize(half)>0) {
        auto v=Cross(from,half);
        return {half.DotReverse(from),v.x,v.y,v.z};
    }
    auto v=Unit(oppositeAxis); // EDI, including when both inputs collapse to zero
    return {0,v.x,v.y,v.z};
}

gpg::Matrix3 Rotation::ToMatrix() const {
    const float x2=x*2.f,y2=y*2.f,z2=z*2.f;
    const float xx=x*x2,yy=y*y2,zz=z*z2;
    const float wx=w*x2,wy=w*y2,wz=w*z2;
    const float xy=x*y2,xz=x*z2,yz=y*z2;
    return {{{1.f-(zz+yy),xy-wz,xz+wy},
             {xy+wz,1.f-(zz+xx),yz-wx},
             {xz-wy,yz+wx,1.f-(yy+xx)}}};
}

gpg::Vector3 Rotation::Rotate(gpg::Vector3 v) const {
    auto m=ToMatrix();
    gpg::Vector3 result{};
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j)
            result[i]=v[j]*m.row[i][j]+result[i];
    return result;
}

} // namespace Moho::draw
