#pragma once
#include "AiPathMath.h"
#include "AiPathSpline.h"
#include "UnitEnums.h"

namespace Moho {
class Unit;
class STIMap;

namespace path_step {
inline gpg::Vector3 Forward(const draw::Rotation& q) {
    return {2*(q.w*q.y+q.z*q.x),2*(q.z*q.y-q.w*q.x),1-2*(q.y*q.y+q.x*q.x)};
}
inline bool Surface(ERuleBPUnitMovementType type) {
    return type==RULEUMT_Water || type==RULEUMT_Hover ||
           type==RULEUMT_Jump || type==RULEUMT_AmphibiousFloating;
}
void Append(CAiPathSpline&,CPathPoint&,const STIMap&,ERuleBPUnitMovementType);
void CheckPosition(const CPathPoint&,const Unit&,const SContinueInfo&,
                   Vector2f oldVelocity,Vector2f velocity,Vector2f acceleration);
} // namespace path_step
} // namespace Moho