#pragma once
#include "manip_probe.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
local bone=k%2==0 and 'joint_2' or 2.5
local world=k%3==0
rate=(k%37-9)*.625
goal=(k%15-8)*.25
accel=k%19+1
if k%5==0 then manip=CreateSlider(unit,bone)
elseif k%5==1 then manip=CreateSlider(unit,bone,goal)
elseif k%5==2 then manip=CreateSlider(unit,bone,0.5,1,-.25)
elseif k%5==3 then manip=CreateSlider(unit,bone,2,-.5,goal,rate)
else manip=CreateSlider(unit,bone,goal,.25,-3.5,rate,world) end
assert(getmetatable(manip)==moho.SlideManipulator)
result=''
function emit(...)
    local v=select(1,...)
    result=result..select('#',...)..':'..(v==manip and 'self' or tostring(v))..','
end
emit(manip:BeenDestroyed())
)lua";
inline const char* Action(U i) {
    switch (i) {
    case 1:return "emit(manip:SetGoal(1.5,goal,0)) emit(manip:SetSpeed(0))";
    case 2:return "emit(manip:SetWorldUnits(k%2==1)) emit(manip:SetSpeed(rate,'extra'))";
    case 3:return "emit(manip:SetGoal(1.5,goal,0)) emit(manip:SetAcceleration(accel))";
    case 4:return "emit(manip:SetDeceleration(accel+1)) emit(manip:SetGoal(goal,1,2))";
    case 7:return "emit(manip:SetWorldUnits(true)) emit(manip:SetSpeed(9.5))";
    case 8:return "emit(manip:SetAcceleration(-1)) emit(manip:SetDeceleration(.25))";
    case 10:return "emit(manip:SetGoal(.125,-.5,0))";
    case 14:return "emit(manip:SetGoal(-goal)) emit(manip:SetSpeed(-10))";
    case 15:return "emit(manip:SetWorldUnits(false)) emit(manip:SetGoal(-goal))";
    case 16:return "emit(manip:SetGoal(1.7,.1,-1.3)) emit(manip:SetSpeed(17))";
    case 18:return "emit(manip:SetAcceleration(5)) emit(manip:SetDeceleration(20))";
    case 21:return "emit(manip:SetGoal(0,-0.0,.5))";
    case 22:return "emit(manip:SetGoal(0,0,.5))";
    default:return nullptr;
    }
}
inline float Scale(U k) { return (k%7+1)*.25f; }
inline float Initial(U n) { return float(int(n%65)-42)*.125f; }
inline constexpr auto destroy="moho.manipulator_methods.Destroy(manip) emit(manip:BeenDestroyed()) emit(manip:SetSpeed(3))";
} // namespace maniptest
