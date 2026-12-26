#include "RotationMath.h"
#include "SimPrecision.h"
#include "DrawBounds.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>

namespace Moho::draw {
namespace {
constexpr float tolerance=.001f;
constexpr float pi=3.14159265358979323846f;

long double ArcTangent(long double y,long double x) {
    long double result;
    __asm__ volatile("fldt %1\n\tfldt %2\n\tfpatan\n\tfstpt %0"
                     : "=m"(result) : "m"(y),"m"(x) : "st");
    return result;
}

Rotation AxisRotation(int axis,float radians) {
    const double half=double(radians)*.5;
    Rotation result{float(Cosine(half)),0,0,0};
    Component(result,axis)=float(Sine(half));
    return result;
}
} // namespace

double Atan2(float y,float x) { return double(ArcTangent(y,x)); }
float& Component(Rotation& q,int index) {
    return index==0 ? q.w : index==1 ? q.x : index==2 ? q.y : q.z;
}
Rotation Negate(const Rotation& q) { return {-q.w,-q.x,-q.y,-q.z}; }
double Dot(const Rotation& a,const Rotation& b) {
    return double(a.x)*b.x+double(a.w)*b.w+double(a.y)*b.y+double(a.z)*b.z;
}
double Length(const Rotation& q) { return std::sqrt(Dot(q,q)); }
void Normalize(Rotation& q) {
    const double n=SimPrecision::Single()
        ? std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z) : Length(q);
    if (n>1.e-6f) {
        const float f=1.f/float(n);
        q={q.w*f,q.x*f,q.y*f,q.z*f};
    } else q={};
}
bool Equal(const Rotation& a,const Rotation& b) {
    return std::fabs(a.w-b.w)<=1.e-6f && std::fabs(a.x-b.x)<=1.e-6f &&
           std::fabs(a.y-b.y)<=1.e-6f && std::fabs(a.z-b.z)<=1.e-6f;
}
bool Equal(gpg::Vector3 a,gpg::Vector3 b) {
    return std::fabs(a.x-b.x)<=tolerance && std::fabs(a.y-b.y)<=tolerance &&
           std::fabs(a.z-b.z)<=tolerance;
}
Rotation RotationZ(float radians) { return AxisRotation(3,radians); }
Rotation RotationX(float radians) { return AxisRotation(1,radians); }
Rotation RotationY(float radians) { return AxisRotation(2,radians); }

Rotation Multiply(const Rotation& a,const Rotation& b) {
    return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
            a.y*b.z+a.w*b.x+a.x*b.w-a.z*b.y,
            a.z*b.x+a.w*b.y+a.y*b.w-a.x*b.z,
            a.x*b.y+a.w*b.z+a.z*b.w-a.y*b.x};
}

Rotation ToRotation(const VAxes3& axes) {
    const auto* m=axes.row;
    const float trace=m[0].x+m[1].y+m[2].z;
    if (trace>0) {
        const double root=SimPrecision::Single() ? std::sqrt(trace+1.f) : std::sqrt(double(trace)+1.);
        const float k=.5f/float(root);
        return {float(root*.5),(m[1].z-m[2].y)*k,(m[2].x-m[0].z)*k,(m[0].y-m[1].x)*k};
    }
    int i=m[1].y>m[0].x ? 1 : 0;
    if (m[2].z>m[i][i]) i=2;
    constexpr int next[]{1,2,0};
    const int j=next[i],k=next[j];
    const double root=SimPrecision::Single()
        ? std::sqrt(m[i][i]-(m[k][k]+m[j][j])+1.f)
        : std::sqrt(double(m[i][i])-(double(m[k][k])+m[j][j])+1.);
    const float s=.5f/float(root);
    gpg::Vector3 v;
    v[i]=float(root*.5);
    v[j]=(m[j][i]+m[i][j])*s;
    v[k]=(m[i][k]+m[k][i])*s;
    return {(m[j][k]-m[k][j])*s,v.x,v.y,v.z};
}

Rotation ToRotation(VEulers3 a) {
    return Multiply(Multiply(RotationY(a.yaw),RotationX(a.pitch)),RotationZ(a.roll));
}

bool LimitAngle(Rotation& q,float radians) {
    const double half=std::fabs(double(radians)*.5);
    if (half>=pi*.5f) return false;
    float s=float(Sine(half));
    if (!(q.z*q.z+q.x*q.x+q.y*q.y>s*s)) return false;
    if (q.w<0) s=-s;
    gpg::Vector3 axis{q.x,q.y,q.z};
    Normalize(axis);
    q={float(Cosine(float(half))),axis.x*s,axis.y*s,axis.z*s};
    return true;
}

Rotation StepRotation(const Rotation& from,const Rotation& to,float radians,bool& reached) {
    auto delta=Multiply({from.w,-from.x,-from.y,-from.z},to);
    if (!LimitAngle(delta,radians)) {
        reached=true;
        return {to.w,gpg::LoadX87(to.x),gpg::LoadX87(to.y),gpg::LoadX87(to.z)};
    }
    reached=false;
    // 0x51d270 inlines the product with a different sequence of additions.
    const auto& a=from;
    const auto& b=delta;
    return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
            a.y*b.z+a.x*b.w+a.w*b.x-a.z*b.y,
            a.z*b.x+a.y*b.w+a.w*b.y-a.x*b.z,
            a.z*b.w+a.x*b.y+a.w*b.z-a.y*b.x};
}

Rotation Slerp(const Rotation& a,const Rotation& to,float t) {
    if (Equal(a,to)) return Rotation::Load(a);
    if (!(t<1)) t=1;
    if (t<0) t=0;
    const float u=1.f-t;
    Rotation b=to;
    float dot=a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z;
    if (dot<0) { dot=-dot; b=Negate(b); }
    if (1.f-dot>tolerance) {
        const double arc=std::acos(double(dot));
        const float angle=float(arc);
        if (arc>=tolerance && pi-angle>=tolerance && std::isfinite(arc)) {
            const long double inv=1.L/Sine(angle);
            const auto left=Sine(double(u)*angle)*inv,right=Sine(double(t)*angle)*inv;
            return {float(a.w*left+b.w*right),float(a.x*left+b.x*right),
                    float(a.y*left+b.y*right),float(a.z*left+b.z*right)};
        }
    }
    Rotation result{a.w*u+b.w*t,a.x*u+b.x*t,a.y*u+b.y*t,a.z*u+b.z*t};
    Normalize(result);
    return result;
}

VEulers3 ToEuler(const VAxes3& m) {
    const auto& z=m.row[2];
    VEulers3 result{0,float(-ArcTangent(z.y,Sqrt(z.x*z.x+z.z*z.z))),0};
    if (std::fabs((double(z.z)+z.x)*0.+z.y)<.999f)
        result.yaw=float(ArcTangent(z.x,z.z));
    const auto x=AxesFromEuler(result).row[0];
    result.roll=float(-ArcTangent(Dot(m.row[1],x),Dot(m.row[0],x)));
    return result;
}

VAxes3 AxesFromEuler(VEulers3 angles) { return RotationAxes(ToRotation(angles)); }

void Orthonormalize(VAxes3& m) {
    auto& x=m.row[0];
    auto& y=m.row[1];
    auto& z=m.row[2];
    x=Cross(y,z);
    Normalize(x);
    z=Cross(x,y);
    Normalize(z);
    y=Cross(z,x);
}

bool IsOrthonormal(const VAxes3& m) {
    for (auto v:m.row) if (!(std::fabs(v.Dot(v)-1.f)<=tolerance)) return false;
    return Equal(m.row[0],Cross(m.row[1],m.row[2]));
}

const VAxes3& IdentityAxes() {
    static constexpr VAxes3 identity{{{1,0,0},{0,1,0},{0,0,1}}};
    return identity;
}

void BuildAxes(VAxes3& out,gpg::Vector3 direction,gpg::Vector3 up) {
    const float n=direction.Dot(direction);
    if (!(n>0)) return; // The original leaves the caller's buffer alone.
    const auto z=direction*(1.f/float(Sqrt(n)));
    auto x=Cross(up,z);
    const float length=x.y*x.y+x.z*x.z+x.x*x.x;
    if (length>0) x*=1.f/float(Sqrt(length));
    else {
        x=Unit({z.z*z.z-(-z.x*z.y),-z.x*z.x-z.y*z.z,z.y*z.y-z.z*z.x});
    }
    out={{x,Cross(z,x),z}};
}

} // namespace Moho::draw
