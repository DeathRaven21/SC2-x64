#pragma once
#include "SimulationCoords.h"
#include "TransformReflect.h"

namespace Moho {
class Unit;

// One movement beat in the spline solver. The two planar vectors use
// positive X and negative Z, including the sign of the turn test.
struct SplineLimits {
    float maxSpeed=0,maxReverse=0,acceleration=0,brake=0,steer=0,radius=0;
    float turnRate=0,facingRate=0;
    SCoordsVec2 delta{},facing{};
    float distance=0,distanceSquared=0,rotateThreshold=0;
    bool rotateOnSpot=false;

    void Update(const Unit&,gpg::Vector3 from,gpg::Vector3 goal,
                gpg::Vector3 forward,float cap,bool geometryOnly=false);       // 0x787f90
    float SpeedLimit(float speed) const;                                      // 0x7885c0
    double StoppingSpeed() const;                                            // 0x788700
};
SplineLimits PathLimits(const Unit&,const VTransform&,gpg::Vector3 goal,
                        float cap,bool geometryOnly=false);                    // 0x787e90
SplineLimits PathLimits(const Unit&,gpg::Vector3 from,gpg::Vector3 goal,
                        gpg::Vector3 forward,float cap);                       // 0x787f60
SCoordsVec2 RotatePathHeading(SCoordsVec2 from,SCoordsVec2 to,float angle);    // 0x788180
void LimitPathVector(gpg::Vector3&,const gpg::Vector3& weights,float limit);   // 0x788360
Quaternionf PathRotation(SCoordsVec2 direction);                               // 0x7887a0
SCoordsVec2 UnitPathDirection(SCoordsVec2);                                   // 0x788830
} // namespace Moho