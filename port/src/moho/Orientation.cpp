#include "Orientation.h"
#include "SimPrecision.h"
#include "LuaVectorMath.h"
#include "WirePrimitives.h"

namespace Moho::draw {
using Vec=gpg::Vector3;

Rotation Orientation(float yaw,float pitch) {
    return ToRotation(VEulers3{0,pitch,yaw});
}

Rotation OrientFromDir(Vec direction) {
    const float y=direction.y;
    if (!Normalize(direction)) return IdentityRotation;
    Vec right{direction.z,0,-direction.x};
    if (!Normalize(right)) {
        constexpr float diagonal=0x1.6a09e6p-1f;
        return {diagonal,y>0 ? -diagonal:diagonal,0,0};
    }
    return ToRotation(VAxes3{{right,Cross(direction,right),direction}});
}

Vec Direction(float yaw,float pitch) {
    auto horizontal=Cosine(pitch);
    return {float(Sine(yaw)*horizontal),float(-Sine(pitch)),float(Cosine(yaw)*horizontal)};
}

void BuildAxes(VAxes3& out,Vec direction) {
    BuildAxes(out,direction,{0,1,0});
}

void HorizontalAxes(VAxes3& out,Vec direction) {
    if (!(direction.Dot(direction)>0)) return;
    out={{{direction.z,0,-direction.x},{0,1,0},{direction.x,0,direction.z}}};
}

Vec ToLocalPoint(const Pose& frame,Vec point) {
    auto [w,x,y,z]=frame.rotation;
    return Rotation{w,-x,-y,-z}.Rotate(point-frame.position);
}

Rotation Inverse(Rotation q) {
    auto [w,x,y,z]=q;
    float square=w*w+x*x+y*y+z*z;
    if (!(square>0)) return {};
    float scale=1.f/square;
    return {w*scale,-(x*scale),-(y*scale),-(z*scale)};
}

// The original evaluates this polynomial on the x87 stack. Its constants
// are single precision. The worker rounds each multiply and addition.
namespace {
template<class Real>
Real ArcPolynomial(Real x) {
    Real polynomial=((-0.0187293f*x+0.074261f)*x-0.2121144f)*x+1.5707288f;
    return polynomial*std::sqrt(Real(1)-x);
}
} // namespace

double ApproxAcos(double x) {
    return SimPrecision::Single() ? ArcPolynomial(float(x)) : ArcPolynomial(x);
}

double ApproxAsin(float x) {
    if (SimPrecision::Single()) return HalfPi-ArcPolynomial(x);
    return HalfPi-ApproxAcos(x);
}
double Pitch(Vec direction) {
    if (SimPrecision::Single()) return -ApproxAsin(direction.y/float(Length(direction)));
    return -(HalfPi-ApproxAcos(double(direction.y)/Length(direction)));
}
double Pitch(Rotation orientation) {
    float x=(orientation.z*orientation.y-orientation.x*orientation.w)*-2;
    if (!(x<1)) x=1;
    if (x< -1) x=-1;
    return ApproxAsin(x);
}

Rotation AlignDirections(Vec from,Vec to) {
    Vec half{from.x+to.x,to.y+from.y,to.z+from.z};
    Normalize(half);
    float w=from.z*half.z+from.x*half.x+from.y*half.y;
    if (w!=0) {
        auto axis=Cross(from,half);
        return {w,axis.x,axis.y,axis.z};
    }
    auto inverseLength=[](float square) {
        return SimPrecision::Single() ? 1.f/std::sqrt(square) : 1./Sqrt(square);
    };
    if (std::fabs(from.x)>=std::fabs(from.y)) {
        double k=inverseLength(from.x*from.x+from.z*from.z);
        return {w,-float(k*from.z),0,float(k*from.x)};
    }
    double k=inverseLength(from.y*from.y+from.z*from.z);
    return {w,0,float(k*from.z),-float(k*from.y)};
}

void AlignUp(Rotation& q,Vec up) {
    if (!(Normalize(up)>0)) return;
    auto d=AlignDirections(RotateY(q),up);
    // This inlined product sums its components in a distinct order.
    q={q.w*d.w-q.x*d.x-q.y*d.y-q.z*d.z,
       q.z*d.y+q.x*d.w+q.w*d.x-q.y*d.z,
       q.w*d.y+q.x*d.z+q.y*d.w-q.z*d.x,
       q.w*d.z+q.z*d.w+q.y*d.x-q.x*d.y};
}

} // namespace Moho::draw
