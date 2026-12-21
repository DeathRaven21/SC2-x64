#pragma once
#include "freshproduction_fixture.h"
#include <cstring>

namespace scriptmovement {
using namespace freshproduction;

inline U FloatBits(float f) {
    U bits;
    std::memcpy(&bits,&f,sizeof bits);
    return bits;
}

struct Trial : Plan {
    std::string create,turn,speed,finish;
    const char* live=R"lua(
local value=(1+math.mod(n,62))/16
actor:SetSpeedMult(value)
actor:SetNavMaxSpeedMultiplier(value)
)lua";
    const char* query=R"lua(
result=result..(actor:IsMobile() and 'M' or 'S')..(actor:IsMoving() and '1' or '0')
local v=actor:CalculateWorldPositionFromRelative({(n-107)/8,-1.125,2.5})
result=result..string.format('/%.9g,%.9g,%.9g',v[1],v[2],v[3])
)lua";
    const char* recoil=R"lua(
assert(not actor:RevertCollisionShape())
actor:RecoilImpulse(n/16, -2.25, '1.0')
actor:RecoilImpulse(0, 1.5, 4)
actor:AddImpulse(1, -3, (n-15)/16)
actor:AddImpulseEx({-1, 2, 3}, nil, 4.5)
)lua";
    const char* ballistic=R"lua(
local x,y,z=(n-11)/16,3.25,-0.125
if math.mod(n,2)==0 then
    actor:AddImpulse(x, y, z, true, math.mod(n,4)==0 and '-5.75' or nil)
else
    actor:AddImpulseEx({x,y,z}, true, math.mod(n,4)==1 and -6.5 or nil)
end
)lua";
    U mode;
    float maxSpeed,maxTurn;
    float pose[7]{1,0,0,0,0,0,0},previous[3]{};
    explicit Trial(U i):Plan(i,false,nullptr),mode(i%4),
        maxSpeed(0.3125f+(i*17%127)*0.37f),maxTurn(0.625f+(i*11%113)*0.23f) {
        switch (i/4%4) {
            case 1: pose[0]=0;pose[2]=1;break;
            case 2: pose[0]=pose[1]=pose[2]=.5f;pose[3]=-.5f;break;
            case 3: pose[0]=.8f;pose[3]=.6f;break;
        }
        pose[4]=previous[0]=float(i%27)*.37f;
        pose[6]=previous[2]=float(i%31)*-1.25f;
        switch (i/16%5) {
            case 1: previous[0]+=1.f;break;
            case 2: previous[1]=-0.f;break;
            case 3: previous[1]=1.f;break;
            case 4: previous[2]+=.125f;break;
        }
        create="n="+std::to_string(i)+" actor=CreateInitialArmyUnit(1,'tank') assert(actor)";
        turn=R"lua(
assert(actor:GetSpeedMult()==1)
local base=(n-47)/32
actor:SetSpeedMult(base)
assert(actor:GetSpeedMult()==base)
actor:SetAccMult(base+0.125)
actor:SetTurnMult(base+0.25)
actor:SetTurnDampingMult(base+0.375)
actor:SetLiftMult(base+0.5)
actor:SetBreakOffTriggerMult(base+0.625)
actor:SetBreakOffDistanceMult(base+0.75)
actor:SetNavMaxTurnSpeedMultiplier(base+0.875)
)lua";
        speed=R"lua(
actor:SetNavMaxSpeedMultiplier((n-18)/64)
assert(actor:GetSpeedMult()==(n-47)/32)
)lua";
        finish=R"lua(
local values={false,0,-2.375,'1.5','bad',true,1.25}
local function arg(j) return values[math.mod(n+j,8)+1] end
actor:SetSpeedMult(arg(0))
actor:SetAccMult(arg(1))
actor:SetTurnMult(arg(2))
actor:SetTurnDampingMult(arg(3))
actor:SetLiftMult(arg(4))
actor:SetBreakOffTriggerMult(arg(5))
actor:SetBreakOffDistanceMult(arg(6))
actor:SetNavMaxTurnSpeedMultiplier(arg(7))
actor:SetNavMaxSpeedMultiplier(arg(3))
result=result..'M'..actor:GetSpeedMult()
)lua";
    }
};
} // namespace scriptmovement
