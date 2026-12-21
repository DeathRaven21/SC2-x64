#include "AiPathTravel.h"
#include "AiPathLimits.h"
#include "AiPathOccupancy.h"
#include "AiPathStep.h"
#include "CommandAttack.h"
#include "CommandMeleeAttack.h"
#include "LuaVectorMath.h"
#include "STIMap.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using gpg::Vector3;
constexpr EPathPointState brakeForward{3},turnBack{4},reverse{5},brakeReverse{6},drive{7},finished{8};
Vector3 Direction(Vector3 v,float distance) {
    constexpr float none=std::numeric_limits<float>::max();
    return distance!=0 ? v*(1.f/distance):Vector3{none,none,none};
}
float SpeedTarget(const SplineLimits& limits,EPathType type,EPathPointState state,
                  float cap,float ratio,bool slowTurn,float alignment) {
    if (state==1 || state==brakeForward || state==turnBack || state==brakeReverse) return 0;
    float speed=std::min(limits.SpeedLimit(ratio),cap);
    if (type==0) {
        float remaining=limits.distance;
        if (limits.brake<remaining)
            remaining=float(std::sqrt(2.L*remaining*limits.brake));
        speed=std::min(speed,remaining);
    }
    if (slowTurn) speed*=(1.f+std::max(-.5f,alignment))*.5f;
    return speed;
}
void Decelerate(Vector2f& velocity,Vector2f axis) {
    float square=path_math::Dot(axis,axis);
    if (square!=0) {
        long double scale=std::sqrt(static_cast<long double>(path_math::Dot(velocity,velocity)))/
                          std::sqrt(static_cast<long double>(square));
        axis={float(axis.x*scale),float(axis.y*scale)};
    }
    velocity={axis.x*.2f+velocity.x*.8f,axis.y*.2f+velocity.y*.8f};
}
} // namespace

void BuildTravelPath(CAiPathSpline& path,const Unit& unit,gpg::Vector3 goal,EPathType type,bool restart) {
    using namespace path_step;
    if (unit.IsDead()) {
        gpg::LOG_Printf("Attempting to generate path spline for a dead unit!!!");
        return;
    }
    path.Reset();
    path.mType=type;
    auto& bp=*unit.GetUnitBlueprint();
    auto& physics=bp.mPhysics;
    bool slowTurn=physics.mTurnRadius>physics.mTurnRate;
    unsigned maxSteps=slowTurn ? 60:20;
    auto forward=Forward(unit.GetTransform().rotation);
    if (std::fabs(forward.y)>.99f) forward={0,0,1};
    CPathPoint point{unit.GetPosition(),forward,drive};
    auto& pos=point.mPosition;
    auto& heading=point.mVelocity;
    auto& state=point.mState;
    auto delta=goal-pos;
    delta.y=0;
    auto length=draw::Sqrt(delta.x*delta.x+delta.z*delta.z);
    if (length<.001f) return;
    float distance=float(length);
    auto toward=Direction(delta,distance);
    auto velocity=unit.GetVelocity();
    float alignment=toward.z*heading.z+toward.y*heading.y+toward.x*heading.x;
    float ratio=float(draw::Sqrt(velocity.x*velocity.x+velocity.z*velocity.z+velocity.y*velocity.y)
                      *10./physics.mMaxSpeed);
    bool canReverse=physics.mMaxSpeedReverse>0 && !physics.mRotateOnSpot;
    if (!restart) {
        // The first speed and alignment checks still use the physical unit.
        pos=path.mContinue.mPosition;
        heading=path.mContinue.mVelocity;
        velocity=path.mContinue.mAcceleration;
        if (path.mContinue.mState!=0) state=path.mContinue.mState;
    } else if (canReverse) {
        auto actual=unit.GetVelocity();
        bool backward=actual.z*heading.z+actual.y*heading.y+actual.x*heading.x<0;
        if (alignment<0 && (ratio<.5f || slowTurn))
            state=ratio<=.01f || backward ? reverse:turnBack;
        else if (backward) state=alignment>=0 ? brakeReverse:reverse;
    }
    bool backing=state==reverse && physics.mBackUpDistance>distance && alignment<-.5f;
    const auto& map=*unit.mSim->mMap;
    const auto movement=unit.mUnitVariable.mMovement;
    const float cap=unit.mGuardState->goalMargin;
    while (state!=finished) {
        path.mContinue={pos,heading,velocity,EPathPointState{0}};
        float scale=1;
        if (physics.mLayerChangeOffsetHeight<-.5f && movement==RULEUMT_AmphibiousFloating) {
            float diff=float(map.TerrainHeight(pos.x,pos.z))-map.WaterElevation();
            float depth=physics.mLayerChangeOffsetHeight*3;
            if (diff>depth && diff<0) scale=std::max(.5f,diff/depth);
        }
        auto limits=PathLimits(unit,pos,goal,heading,scale*cap);
        Vector2f old{velocity.x,-velocity.z};
        float speed=float(draw::Sqrt(path_math::Dot(old,old)));
        float turn=std::max(limits.turnRate,speed/limits.radius);
        if (type==2) {
            limits.acceleration*=2;
            limits.brake*=2;
            turn*=2;
        }
        auto f=limits.facing;
        if (backing) f={-f.x,-f.z};
        f=RotatePathHeading(f,limits.delta,turn);
        if (backing) f={-f.x,-f.z};
        heading={f.x,0,-f.z};
        bool reversed=state==reverse || state==brakeReverse || state==2;
        Vector2f axis{f.x,f.z};
        if (reversed) axis=path_math::Negate(axis);
        auto lateral=path_math::Perpendicular(old,axis);
        path_math::Limit(lateral,limits.steer);
        auto v=old-lateral;
        float maxSpeed=reversed ? limits.maxReverse:limits.maxSpeed;
        float desired=SpeedTarget(limits,type,state,maxSpeed,ratio,slowTurn,backing ? -alignment:alignment);
        if (desired<.001f) Decelerate(v,axis);
        auto change=path_math::Scale(axis,desired)-v;
        path_math::Limit(change,path_math::Dot(change,v)>0 ? limits.acceleration:limits.brake);
        path_math::AddTo(v,change);
        path_math::Limit(v,maxSpeed);
        velocity={v.x,0,-v.y};
        pos.x+=velocity.x;
        pos.z+=velocity.z;
        auto rawSpeed=draw::Sqrt(path_math::Dot(v,v));
        speed=float(rawSpeed);
        ratio=float(rawSpeed/limits.maxSpeed);
        CheckPosition(point,unit,path.mContinue,old,v,change);
        Append(path,point,map,movement);
        delta=goal-pos;
        delta.y=0;
        distance=float(draw::Sqrt(delta.z*delta.z+delta.x*delta.x));
        if (path.mPoints.size()>=maxSteps || distance<.001f) {
            path.mContinue.mState=state;
            state=finished;
        }
        toward=Direction(delta,distance);
        alignment=heading.z*toward.z+toward.x*heading.x+toward.y*0.f;
        if (InSameFootprintCell(unit,goal)) state=finished;
        if (state==brakeForward) {
            if (ratio<=.01f) state=finished;
        } else if (state==turnBack) {
            if (ratio<=.01f) state=canReverse ? reverse:drive;
        } else if (state==brakeReverse) {
            if (ratio<=.01f) state=backing ? finished:drive;
        } else if (state==drive || state==reverse) {
            float rate=std::max(physics.mMaxBrake,physics.mMaxAcceleration);
            float perSecond=speed*10.f;
            float stopping=rate>0 ? perSecond*perSecond/(2*rate):0;
            auto ahead=[&] {
                auto offset=velocity;
                draw::SetMagnitude(offset,std::max(bp.mSizeX,bp.mSizeZ)+stopping);
                return pos+offset;
            };
            if (state==reverse) {
                if (AttackPositionBlocked(unit,ahead()) ||
                    (backing ? stopping>distance:alignment>.15f)) state=brakeReverse;
            } else {
                if (type==0 && stopping>distance) state=brakeForward;
                if (alignment<.866f) {
                    auto prediction=ahead();
                    if (AttackPositionBlocked(unit,prediction) ||
                        (slowTurn && PathUnitBlocked(unit,prediction))) state=turnBack;
                }
            }
        }
    }
    path.mUnknown244=unsigned(path.mPoints.size());
}
} // namespace Moho