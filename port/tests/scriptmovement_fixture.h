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
    U mode;
    float maxSpeed,maxTurn;
    explicit Trial(U i):Plan(i,false,nullptr),mode(i%4),
        maxSpeed(0.3125f+(i*17%127)*0.37f),maxTurn(0.625f+(i*11%113)*0.23f) {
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
