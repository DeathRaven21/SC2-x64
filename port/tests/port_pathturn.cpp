#include "pathturn_native.h"

namespace pathturn {
struct Native : Body {
    Unit unit;
    void Dump(const SplineLimits& limits,float speed) {
        Print(limits.maxSpeed);Print(limits.maxReverse);
        Print(limits.acceleration);Print(limits.brake);Print(limits.steer);Print(limits.radius);
        Print(limits.turnRate);Print(limits.facingRate);Print(limits.delta.x);Print(limits.delta.z);
        Print(limits.facing.x);Print(limits.facing.z);
        Print(limits.distance);Print(limits.distanceSquared);Print(limits.rotateThreshold);
        Print(U(limits.rotateOnSpot));
        Print(limits.SpeedLimit(speed));
        Print(limits.StoppingSpeed());
    }
    void Run(const Input& d) {
        Configure(unit,d);
        auto limits=PathLimits(unit,d.from,d.goal,d.forward,d.cap);
        Dump(limits,d.speed);
        limits.Update(unit,d.goal,d.from,d.forward,d.cap*.2f,true);
        Dump(limits,d.speed);
        Dump(PathLimits(unit,unit.GetTransform(),d.goal,d.cap),d.speed);
        Dump(PathLimits(unit,unit.GetTransform(),d.goal,d.cap,true),d.speed);
        SCoordsVec2 from{d.forward.x,d.forward.z},to{d.goal.x-d.from.x,d.goal.z-d.from.z};
        Print(RotatePathHeading(from,to,d.angle));
        Print(RotatePathHeading(to,from,d.angle));
        Print(PathRotation(from));
        Print(UnitPathDirection(from));
        for (float limit:{0.f,d.speed,d.cap}) {
            auto v=d.forward;
            auto weights=d.goal-d.from;
            LimitPathVector(v,weights,limit);
            Print(v);
        }
    }
};
} // namespace pathturn
int main(int argc,char** argv) { return pathturn::Run<pathturn::Native>(argc,argv); }