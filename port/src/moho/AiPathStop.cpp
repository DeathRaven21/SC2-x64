#include "AiPathStop.h"
#include "AiPathStep.h"
#include "AiPathLimits.h"
#include "LuaVectorMath.h"
#include "STIMap.h"
#include "Sim.h"
#include "Unit.h"
#include "gpg/Log.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace path_step {
void Append(CAiPathSpline& path,CPathPoint& point,const STIMap& map,ERuleBPUnitMovementType movement) {
    auto& p=point.mPosition;
    p.y=Surface(movement) ? map.SurfaceHeight(p.x,p.z):float(map.TerrainHeight(p.x,p.z));
    path.mPoints.InsertRange(path.mPoints.end(),&point,&point+1);
}

void CheckPosition(const CPathPoint& point,const Unit& unit,const SContinueInfo& previous,
                   Vector2f oldVelocity,Vector2f velocity,Vector2f acceleration) {
    auto p=point.mPosition;
    if (!std::isnan(p.x) && !std::isnan(p.y) && !std::isnan(p.z)) return;
    gpg::LOG_Printf("unit = %s\n",unit.GetBlueprintId());
    auto pos=unit.GetPosition();
    gpg::LOG_Printf("curPos = %f, %f, %f\n",pos.x,pos.y,pos.z);
    gpg::LOG_Printf("oldVel = %f, %f\n",oldVelocity.x,oldVelocity.y);
    gpg::LOG_Printf("v = %f, %f\n",velocity.x,velocity.y);
    gpg::LOG_Printf("prevSpeed = %f\n",draw::Length(previous.mAcceleration));
    auto start=previous.mPosition;
    gpg::LOG_Printf("prevPos = %f, %f, %f\n",start.x,start.y,start.z);
    gpg::LOG_Printf("acc = %f, %f\n",acceleration.x,acceleration.y);
}
} // namespace path_step

void BuildStopPath(CAiPathSpline& path,const Unit& unit,EPathType type) {
    using namespace path_step;
    if (type!=3 && type!=4) throw std::invalid_argument("stop path type");
    path.Reset();
    path.mType=type;
    auto forward=Forward(unit.GetTransform().rotation);
    CPathPoint point{unit.GetPosition(),forward,EPathPointState{1}};
    const float cap=unit.mGuardState->goalMargin;
    const float speed=float(draw::Length(unit.GetVelocity()));
    auto velocity=forward;
    draw::SetMagnitude(velocity,speed);
    auto actual=unit.GetVelocity();
    constexpr float missing=std::numeric_limits<float>::max();
    auto direction=speed!=0 ? actual*(1.f/speed):gpg::Vector3{missing,missing,missing};
    if (direction.y*forward.y+direction.z*forward.z+direction.x*forward.x<0) {
        velocity*=-1.f;
        point.mState=EPathPointState{2};
    }
    const auto movement=unit.mUnitVariable.mMovement;
    const auto& map=*unit.mSim->mMap;
    do {
        auto& pos=point.mPosition;
        path.mContinue={pos,forward,velocity,EPathPointState{0}};
        auto limits=PathLimits(unit,pos,pos+direction,direction,cap);
        Vector2f v{velocity.x,-velocity.z},old=v,change=path_math::Negate(v);
        float square=path_math::Dot(v,v);
        if (square>0) {
            float rate=path_math::Dot(change,v)>0 ? limits.acceleration:limits.brake;
            if (type==4) rate*=2;
            path_math::Limit(change,rate);
            path_math::AddTo(v,change);
            path_math::Limit(v,limits.maxSpeed);
            if (path_math::Dot(v,v)>1.e-6f) {
                // A zero brake or a delta below one float step would leave
                // the original stop loop unable to reach its terminal state.
                if (v.x==old.x && v.y==old.y)
                    throw std::logic_error("stop path did not decelerate");
                velocity={v.x,0,-v.y};
                pos.x+=velocity.x;
                pos.z+=velocity.z;
            } else {
                velocity={};
                square=0;
            }
        }
        CheckPosition(point,unit,path.mContinue,old,v,change);
        if (square<=1.e-6f && (type==3 || path.mPoints.size()>5))
            point.mState=EPathPointState{8};
        Append(path,point,map,movement);
    } while (point.mState!=8);
    path.mUnknown244=unsigned(path.mPoints.size());
}
} // namespace Moho