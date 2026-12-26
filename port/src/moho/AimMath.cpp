#include "AimMath.h"
#include "LuaVectorMath.h"
#include "ProjectileBlueprint.h"
#include "SimPrecision.h"
#include <limits>

namespace Moho {
using Vec=gpg::Vector3;

bool SPhysConstants::BallisticAngles(Vec source,Vec target,float speed,float* high,float* low) const {
    float distance=float(draw::DistanceXZ(target,source));
    float square=distance*distance;
    float drop=-(mGravity.y*square)/(speed*speed*2);
    float delta=square-(drop-(source.y-target.y))*drop*4;
    if (delta<0) return false;
    // 0x693520 keeps the root on the x87 stack. In the simulation
    // worker the subtraction for a shallow trajectory loses precision
    // before the divide and FPATAN.
    auto angles=[&](auto root) {
        if (high) *high=-float(std::atan(double((root+distance)/(drop*2))));
        if (low) *low=-float(std::atan(double((distance-root)/(drop*2))));
    };
    if (SimPrecision::Single()) angles(std::sqrt(delta));
    else angles(draw::Sqrt(delta));
    return true;
}

namespace draw {
Vec BallisticDirection(Vec source,Vec target,float pitch) {
    Vec v{target.x-source.x,0,target.z-source.z};
    SetMagnitude(v,float(Cosine(pitch)));
    v.y=-float(Sine(pitch));
    return v;
}

namespace {
// 0x708100. The angle term uses a sine approximation evaluated at pi/2
// minus the dot product. The game does not substitute acos or clamp it.
Vec DirectLead(Vec source,float speed,Vec target,Vec velocity) {
    double n=Sqrt(velocity.Dot(velocity));
    if (n<.001f) return target;
    auto offset=source-target;
    double d=Sqrt(offset.y*offset.y+offset.z*offset.z+offset.x*offset.x);
    if (d*d<.0001f) return target;

    float magnitude=float(n),distance=float(d);
    constexpr float limit=std::numeric_limits<float>::max();
    constexpr Vec invalid{limit,limit,limit};
    auto a=distance==0 ? invalid : offset*(1.f/distance);
    auto b=magnitude==0 ? invalid : velocity*(1.f/magnitude);
    float angle=HalfPi-(b.z*a.z+b.x*a.x+b.y*a.y);
    float diff=magnitude*magnitude-speed*speed;
    if (diff*diff<.0001f) return target;
    float square=angle*angle;
    float scale=((square*.00761f-.16605f)*square+1)*angle*distance*magnitude;
    float delta=scale*scale-diff*distance*distance;
    if (delta<0) return target;
    float time=SimPrecision::Single() ? (scale-std::sqrt(delta))/diff : float((scale-Sqrt(delta))/diff);
    return target+velocity*time;
}

// 0x7083e0. Resolve time along the horizontal projection only, but apply
// the final time to all three components of the target velocity.
template<class Real>
Vec GravityLead(const Pose& muzzle,float speed,Vec target,Vec velocity) {
    auto [w,x,y,z]=muzzle.rotation;
    float fx=(z*x+w*y)*2,fz=1-(y*y+x*x)*2;
    Real horizontal=std::sqrt(Real(fx*fx+fz*fz))*speed;
    if (!(horizontal>.001f)) return target;
    float reciprocal=float(Real(1)/horizontal);
    auto timeTo=[&](Vec point) { return Real(LengthXZ(muzzle.position-point))*reciprocal; };
    float time=float(timeTo(target));
    for (int i=0;i<10;++i) {
        Real next=timeTo(target+velocity*time);
        Real change=std::abs(next-time);
        time=float(next);
        if (!(change>.1f)) break;
    }
    return target+velocity*time;
}
} // namespace

Vec LeadTarget(const RProjectileBlueprintPhysics* physics,const Pose& muzzle,
               float speed,Vec target,Vec velocity) {
    if (!physics || !physics->mUseGravity) return DirectLead(muzzle.position,speed,target,velocity);
    return SimPrecision::Single() ? GravityLead<float>(muzzle,speed,target,velocity)
                                  : GravityLead<double>(muzzle,speed,target,velocity);
}

bool AimAngles(const gpg::Matrix3& m,VEulers3& out) {
    const auto& r=m.row;
    float y=r[1].z;
    if (y<1 && y> -1) {
        out.yaw=float(Atan2(r[0].z,r[2].z));
        out.pitch=float(Asin(-y));
        out.roll=float(Atan2(r[1].x,r[1].y));
        return true;
    }
    out.pitch=y<1 ? HalfPi:-HalfPi;
    out.roll=0;
    out.yaw=float(Atan2(y<1 ? r[0].y:-r[0].y,r[0].x));
    return false;
}

Vec Unrotate(Rotation q,Vec v) { return Rotation{q.w,-q.x,-q.y,-q.z}.Rotate(v); }
double AimHeading(Point2 p) { return Atan2(p.x,p.y); }
double AimHeading(Rotation q) {
    auto [w,x,y,z]=q;
    return Atan2((z*x+w*y)*2,1-(y*y+x*x)*2);
}

// The lower comparison is made before the x87 result is stored. The
// upper test and both adjustments use the rounded value.
float WrapAngle(double angle) {
    // Both 0x70b790 and 0x9bd9f0 lose the sign of zero on input. A negative
    // whole turn, however, yields a negative zero remainder.
    if (angle==0) return 0.f;
    double reduced=std::fmod(angle,double(TwoPi));
    float value=float(reduced);
    if (reduced< -Pi) return value+TwoPi;
    return value>Pi ? value-TwoPi : value;
}
} // namespace draw
} // namespace Moho
