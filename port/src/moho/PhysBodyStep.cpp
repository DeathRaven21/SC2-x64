#include "PhysBody.h"
#include "SimPrecision.h"
#include "LuaVectorMath.h"
#include "RotationMath.h"
#include <cmath>
#include <limits>

namespace Moho {
draw::Rotation AngularStep(gpg::Vector3 delta) {                                        // 0x787e30
    float radians=float(draw::Normalize(delta));
    return draw::AxisAngle(delta,radians);
}

namespace {
using Vec=gpg::Vector3;
Vec ScaleAxes(Vec v,Vec inverse) {
    return {inverse.x*v.x,inverse.y*v.y,inverse.z*v.z};
}
} // namespace

void SPhysBody::AdvanceLinear(float dt,Vec force) {
    auto previous=mVelocity;
    mVelocity=mVelocity+(force*(dt/mMass)+mConstants->mGravity*dt);
    mPosition=mPosition+(mVelocity+previous)*(dt*.5f);
}

void SPhysBody::AdvanceAngular(float dt,Vec torque) {
    auto previous=mAngularMomentum;
    mAngularMomentum=mAngularMomentum+torque*dt;
    Vec average=(mAngularMomentum+previous)*(dt*.5f);
    auto& q=mRotation;
    draw::Rotation inverse{q.w,-q.x,-q.y,-q.z};
    auto step=AngularStep(ScaleAxes(inverse.Rotate(average),mInverseInertia));
    q=draw::Multiply(q,step);
    draw::Normalize(q);
}

void SPhysBody::AdvanceForces(float dt,Vec force,Vec torque) {
    AdvanceLinear(dt,force);
    AdvanceAngular(dt,torque);
}

void SPhysBody::AdvanceFall(float dt,float density) {
    auto previous=mVelocity;
    Vec gravity=mConstants->mGravity;
    auto dv=gravity*.5f*dt;
    if (dv.y>=0) dv.y=-.05f;
    mVelocity=mVelocity+dv;
    // The speed cap uses the full gravity and the falling mass. Only the
    // vertical velocity increment above has a fallback for zero gravity.
    auto terminal=[&](auto area) {
        using Real=decltype(area);
        auto numerator=-Real(gravity.y)*dt*mFallingMass*2;
        auto denominator=area*density*Real(.5);
        return float(std::sqrt(numerator/denominator));
    };
    draw::LimitMagnitude(mVelocity,SimPrecision::Single() ? terminal(mDragArea)
                                                         : terminal(static_cast<long double>(mDragArea)));
    mPosition=mPosition+(mVelocity+previous)*(dt*.5f);
}

void SPhysBody::AdvanceTumble(float dt,Vec momentum) {
    mAngularMomentum=momentum*dt;
    auto step=AngularStep(ScaleAxes(mAngularMomentum,mInverseInertia));
    auto& q=mRotation;
    // This path sums the Y and Z products in a different order from
    // AdvanceAngular. Preserve the intermediate single-precision rounding.
    q={q.w*step.w-q.x*step.x-q.y*step.y-q.z*step.z,
       q.y*step.z+q.w*step.x+q.x*step.w-q.z*step.y,
       q.z*step.x+q.y*step.w+q.w*step.y-q.x*step.z,
       q.z*step.w+q.x*step.y+q.w*step.z-q.y*step.x};
    draw::Normalize(q);
}

void SPhysBody::AdvanceBallistic(float dt,Vec momentum,float density) {
    AdvanceFall(dt,density);
    AdvanceTumble(dt,momentum);
}

void SPhysBody::Impulse(Vec impulse,Vec point) {
    constexpr float maximum=std::numeric_limits<float>::max();
    auto change=mMass!=0 ? impulse*(1.f/mMass):Vec{maximum,maximum,maximum};
    mVelocity=mVelocity+change;
    mAngularMomentum=mAngularMomentum+draw::Cross(point-mPosition,impulse);
}

void SPhysBody::LocalImpulse(Vec impulse,Vec point) {
    auto origin=mPosition-mRotation.Rotate(mOffset);
    Impulse(mRotation.Rotate(impulse),mRotation.Rotate(point)+origin);
}
} // namespace Moho
