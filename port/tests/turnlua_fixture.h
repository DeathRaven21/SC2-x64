#pragma once
#include "manip_probe.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
manip=CreateTurnController(unit,k%2==0 and 'joint_2' or 2.5,({false,true,0,'false'})[1+k%5])
assert(getmetatable(manip)==moho.TurnManipulator)
result=''
function speed(...)
    result=result..select('#',manip:SetTurningSpeed(...))..','
end
function params(...)
    result=result..select('#',manip:SetTurningParams(...))..','
end
)lua";

inline const char* Action(U j) {
    switch (j) {
    case 1: return "params(0,0,-.5,.5,0,0) speed(.06)";
    case 5: return "params(-.2,.4,-.8,1,-.5,.5) speed(9)";
    case 10:return "params(.1,.2,-.2,.2,-.5,-.15) speed(-.02)";
    case 14:return "params(0,0,.1,-.1,0,0) speed(0)";
    case 16:return "params(-3.25,3.25,-3.25,3.25,-.25,.25) speed('.42')";
    case 21:return "params(-.25,.25,nil,{},0,0) speed()";
    default:return nullptr;
    }
}
inline float Sample(U i) { return float(int((i*83+5)%127)-63)*.03125f; }
struct Frame {
    float x,y,z,fx,fz,w=1,qx=0,qy=0,qz=0;
    bool agent;
    Frame(U i,U j)
        : x(Sample(i-j)),y(Sample(i+j)),z(Sample(i+3*j)),
          fx(Sample(i+2*j)),fz(Sample(i-4*j)),agent((i+j)&2) {
        if (j==2 || j==3) { x=.25f;y=1;z=1.5f-(j==3); }
        if (j==6 || j==7) { x=.25f;y=1;z=-.5f;fx=0;fz=-1; }
        if (j==20) fx=fz=0;
        switch (i%4) {
        case 1: w=.8f;qy=.6f;break;
        case 2: w=.5f;qx=.5f;qy=-.5f;qz=.5f;break;
        case 3: w=.6f;qx=-.8f;break;
        }
    }
};
} // namespace maniptest
