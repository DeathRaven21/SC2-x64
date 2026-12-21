#pragma once
#include "manip_probe.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
manip=CreateThrustController(unit, k%2==0 and 'Thruster' or 'Long thruster label', k%2==0 and 'joint_2' or 2.5)
assert(getmetatable(manip)==moho.ThrustManipulator)
result=''
function params(...)
    result=result..select('#',manip:SetThrustingParam(...))..','
end
)lua";

inline const char* Action(U j) {
    switch (j) {
    case 1: return "params(0,0,-.5,.5,0,0,100,.06)";
    case 5: return "params(-.2,.4,-.8,1,-.5,.5,-1,.25)";
    case 10:return "params(-1,1,-.2,.2,0,0,-15,.02)";
    case 14:return "params(0,0,.1,-.1,0,0,0,0)";
    case 16:return "params(-3.25,3.25,-3.25,3.25,-.25,.25,1,4)";
    case 21:return "params(-.25,.25,nil,{},0,0)";
    default:return nullptr;
    }
}
inline float Sample(U i) { return float(int((i*83+5)%127)-63)*.03125f; }
struct Frame {
    float vx,vy,vz,fx,fy,fz,yaw;
    Frame(U i,U j)
        : vx(Sample(i-j)),vy(Sample(i+j)),vz(Sample(i+3*j)),
          fx(Sample(i+2*j)),fy(Sample(i-4*j)),fz(Sample(i+2*j+5)),yaw(Sample(i+j+8)*.0625f) {
        if (j==20) vx=vy=vz=fx=fy=fz=yaw=0;
    }
};
} // namespace maniptest
