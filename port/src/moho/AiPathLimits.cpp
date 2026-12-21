#include "AiPathLimits.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>

namespace Moho {
void SplineLimits::Update(const Unit& unit,gpg::Vector3 from,gpg::Vector3 goal,
                          gpg::Vector3 forward,float cap,bool geometryOnly) {
    const auto& p=unit.GetUnitBlueprint()->mPhysics;
    const auto& factors=unit.GetAttributes().mValues;
    constexpr float degreesPerTick=.001745329238474369f;
    turnRate=p.mTurnRate*factors[4]*degreesPerTick;
    facingRate=p.mTurnFacingRate*factors[4]*degreesPerTick;
    delta={goal.x-from.x,-(goal.z-from.z)};
    distanceSquared=delta.x*delta.x+delta.z*delta.z;
    distance=float(draw::Sqrt(distanceSquared));
    facing={forward.x,-forward.z};
    NormalizePathDirection(facing);
    if (geometryOnly) return;
    auto perTick=[&](float n) { return (cap>n ? n:cap)*factors[2]*.1f; };
    maxSpeed=perTick(p.mMaxSpeed);
    maxReverse=perTick(p.mMaxSpeedReverse);
    acceleration=p.mMaxAcceleration*factors[3]*.01f;
    brake=p.mMaxBrake!=0 ? p.mMaxBrake*factors[3]*.01f:acceleration;
    steer=p.mMaxSteerForce!=0 ? p.mMaxSteerForce*factors[3]*.01f:acceleration;
    // 0x10790e0 stores positive infinity for blueprints without a radius.
    radius=p.mTurnRadius!=0 ? p.mTurnRadius/factors[4]:std::numeric_limits<float>::infinity();
    rotateOnSpot=p.mRotateOnSpot;
    rotateThreshold=gpg::LoadX87(p.mRotateOnSpotThreshold);
}

SplineLimits PathLimits(const Unit& unit,const VTransform& pose,gpg::Vector3 goal,
                        float cap,bool geometryOnly) {
    auto m=pose.rotation.ToMatrix();
    SplineLimits result;
    result.Update(unit,{pose.position.x,0,pose.position.z},goal,
                  {m.row[0].z,m.row[1].z,m.row[2].z},cap,geometryOnly);
    return result;
}
SplineLimits PathLimits(const Unit& unit,gpg::Vector3 from,gpg::Vector3 goal,
                        gpg::Vector3 forward,float cap) {
    SplineLimits result;
    result.Update(unit,from,goal,forward,cap);
    return result;
}

SCoordsVec2 RotatePathHeading(SCoordsVec2 from,SCoordsVec2 to,float angle) {
    constexpr float pi=3.1415927410125732f;
    if (!(angle<pi)) angle=pi;
    auto length=[](SCoordsVec2 v) { return float(draw::Sqrt(v.z*v.z+v.x*v.x)); };
    float a=length(from),b=length(to);
    float cosine=float(draw::Cosine(angle));
    if (a*b==0) return from;
    if (to.z*from.z+to.x*from.x>=cosine*(b*a)) {
        float ratio=a/b;
        return {to.x*ratio,to.z*ratio};
    }
    // The original uses a short sine polynomial and normalizes the
    // resulting rotation only if its squared length drifts by over .001.
    float square=angle*angle;
    float sine=(((square*.00761f-.16605f)*square)+1.f)*angle;
    if (to.z*from.x-from.z*to.x<0) sine=-sine;
    SCoordsVec2 turn{cosine,sine};
    if (std::fabs((sine*sine+cosine*cosine)-1.f)>.001f)
        NormalizePathDirection(turn);
    return {turn.x*from.x-turn.z*from.z,turn.x*from.z+turn.z*from.x};
}

void LimitPathVector(gpg::Vector3& v,const gpg::Vector3& weights,float limit) {
    auto lengthSquared=[&] { return v.x*v.x+v.y*v.y+v.z*v.z; };
    float square=lengthSquared();
    if (!(square>limit*limit)) return;
    double excess=std::sqrt(double(square))-limit;
    v.x=float(v.x*(limit+weights.x*excess));
    v.y=float(v.y*(limit+weights.y*excess));
    v.z=float(v.z*(limit+weights.z*excess));
    float scale=float(limit/draw::Sqrt(lengthSquared()));
    v.x*=scale;
    v.y*=scale;
    v.z*=scale;
}

float SplineLimits::SpeedLimit(float speed) const {
    if (rotateOnSpot && rotateThreshold>speed) {
        float inv=float(1.0/draw::Sqrt(delta.x*delta.x+delta.z*delta.z));
        float dot=facing.z*(delta.z*inv)+facing.x*(delta.x*inv);
        return .98f>dot ? 0.f:maxSpeed;
    }
    float cross=facing.x*delta.z-facing.z*delta.x;
    float r=cross==0 ? 0.f:std::fabs((distanceSquared*.5f)/cross);
    if (r<radius) return r!=0 ? turnRate*r*.5f:maxSpeed;
    // The original returns the positive radius itself on this branch.
    return radius<0 ? 0.f:radius;
}

double SplineLimits::StoppingSpeed() const {
    if (brake>=distance) return distance;
    return std::sqrt(double(brake)*distance*2);
}

Quaternionf PathRotation(SCoordsVec2 direction) {
    VAxes3 axes;
    axes.row[0]={-direction.z,0,-direction.x};
    axes.row[1]={0,1,0};
    axes.row[2]={direction.x,0,-direction.z};
    return draw::ToRotation(axes);
}

SCoordsVec2 UnitPathDirection(SCoordsVec2 v) {
    // Only the X component uses the rounded reciprocal.
    double inv=1./draw::Sqrt(v.x*v.x+v.z*v.z);
    return {v.x*float(inv),float(v.z*inv)};
}
} // namespace Moho