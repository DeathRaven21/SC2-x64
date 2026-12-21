#pragma once
#include "unitspawn_fixture.h"

namespace factoryline {
using unitspawn::U;
using unitspawn::Check;
using unitspawn::Raw;
using unitspawn::Show;
using unitspawn::Sample;
using unitspawn::index;

constexpr auto buildScript=R"lua(
function unit:OnAssignedFocusEntity() result=result..'F' end
function unit:OnConsumptionActive() result=result..'+' end
function unit:OnConsumptionInActive() result=result..'-' end
function unit:OnStartBuild(t,mode) result=result..'('..mode end
function unit:OnStopBuild(t,mode) result=result..mode..')' end
function unit:OnBuildProgress(t,before,current) result=result..'p' end
function unit:OnBeingBuiltProgress(t,before,current) result=result..'q' end
function unit:OnBuildPreRelease(t) result=result..'R' end
function unit:OnBeingBuiltPreRelease(t) result=result..'r' end
)lua";

struct Order {
    bool instant=index%13==4;
    float rate=1+(index%4)*.5f;
    float seconds=.25f+(index%5)*.125f;
    float delay=index%3==0?.125f:0;
    bool Active(U tick) const { return tick && (tick!=2 || !(index&1)); }
    bool Busy(U tick) const { return tick==4 && (index&2); }
};
} // namespace factoryline
