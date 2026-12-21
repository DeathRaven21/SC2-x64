#pragma once
#include "factoryline_fixture.h"

namespace production {
using namespace factoryline;
constexpr auto setupQueue=R"lua(
getmetatable(unit).__index=unit_methods
local start,stop=unit.OnStartBuild,unit.OnStopBuild
function unit:OnFailedToBuild() result=result..'x' end
function unit:OnFailedToBeBuilt() result=result..'y' end
function unit:OnStartBuild(target,mode)
    start(self,target,mode)
    target:SetBlockCommandQueue(true)
    self:SetConsumptionActive(true)
end
function unit:OnStopBuild(target,mode)
    self:SetConsumptionActive(false)
    stop(self,target,mode)
end
function unit:OnCreate()
    self:SetBuildCostMultiplier('ENERGY',.75)
    self:SetBuildCostMultiplier('MASS',1.25)
    result=result..'C'
end
)lua";
struct Plan {
    U buildTicks=36;
    float availableEnergy=80,availableMass=90,originZ=12;
    float energyScale=.75f,massScale=1.25f;
    bool excluded=false;
    U quantity=index%3==0?2:1;
    U funded=index&1?3:0;
    U id=index+235;
    float energy=4.f+2.f*(index%5),mass=1.f+(index%9);
    float rate=2.f+.25f*(index%5);
    float time=.25f+.125f*(index%7);
    bool instant=index%7==2;
    bool rally=bool(index&2);
    bool cancel=index%5==3 && !instant;
};
} // namespace production
