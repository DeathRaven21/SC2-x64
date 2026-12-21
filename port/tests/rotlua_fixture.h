#pragma once
#include "manip_probe.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
local a={"x","y","z","-x","-y","-z","+X","Y","Z","no axis","+-Y"}
local axis=a[k%#a+1]
local bone=k%4==1 and 'joint_1' or 1.5
rate=k%353-103
target=k%719-170
accel=k%200+12
goal=k%361-180
if k%4==0 then manip=CreateRotator(unit,bone,axis)
elseif k%4==1 then manip=CreateRotator(unit,bone,axis,goal)
elseif k%4==2 then manip=CreateRotator(unit,bone,axis,nil,rate,accel,target)
else manip=CreateRotator(unit,bone,axis,goal,rate,accel,target) end
assert(getmetatable(manip)==moho.RotateManipulator)
result=''
function emit(...)
    local v=select(1,...)
    if v==manip then v='self' elseif type(v)=='function' then v='function' end
    result=result..select('#',...)..':'..tostring(v)..','
end
function angle() emit(manip:GetCurrentAngle()) end
angle()
)lua";
inline const char* Action(U i) {
    switch (i) {
    case 1:return "angle() emit(manip:SetSpeed(rate)) emit(manip:SetAccel(accel))";
    case 2:return "emit(manip:SetGoal(goal)) emit(manip:SetCurrentAngle(-15))";
    case 3:return "emit(manip:SetFollowBone(2))";
    case 4:return "angle() emit(manip:SetFollowBone('joint_0'))";
    case 5:return "emit(manip:ClearFollowBone())";
    case 6:return "emit(manip:ClearGoal()) emit(manip:SetTargetSpeed(target))";
    case 7:return "emit(manip:SetSpeed(rate,'extra'))";
    case 9:return "emit(manip:SetSpinDown(true))";
    case 12:return "emit(manip:SetSpeed(1)) emit(manip:SetAccel(250)) emit(manip:SetTargetSpeed(100))";
    case 13:return "emit(manip:SetCurrentAngle(.1))";
    case 15:return "emit(manip:SetTargetSpeed(0)) emit(manip:SetSpeed(230))";
    case 17:return "angle() emit(manip:SetSpinDown(false)) emit(manip:SetAccel(0))";
    case 18:return "emit(manip:SetSpeed(-120)) emit(manip:SetGoal(-510))";
    case 20:return "emit(manip:SetSpeed(50000))";
    case 22:return "angle() emit(manip:ClearGoal()) emit(manip:SetSpeed(120)) emit(manip:SetTargetSpeed(120))";
    case 23:return "angle()";
    default:return nullptr;
    }
}
inline float Initial(U n) { return float(int(n%65)-42)*.125f; }
} // namespace maniptest
