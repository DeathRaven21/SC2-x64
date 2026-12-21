#pragma once
#include "freshproduction_fixture.h"

namespace unitmelee {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    float targetX,targetZ;
    bool stationary;
    explicit Trial(U i) : Plan(i,false,nullptr),stationary(i%3==0) {
        targetX=x+float(int(i%17)-8)*2.375f;
        targetZ=z+float(int(i%19)-9)*2.25f;
        if (i%11==3) targetX=3.25f;
        if (i%11==5) targetZ=4.5f;
        if (targetX==x && targetZ==z) targetZ+=8;
        if (i%3==2) {
            std::string pattern="Footprint={SizeX=1,SizeZ=1";
            records.replace(records.find(pattern),pattern.size(),"Footprint={SizeX=2,SizeZ=3");
        }
        callbacks+=R"(
function unit:OnCreate()
    if actor then target=self else actor=self end
end
)";
        probe=R"(
local function check()
    local ok=actor:HasMeleeSpaceAroundTarget(target)
    assert(type(ok)=='boolean')
    result=result..(ok and 'Y' or 'N')
end
check()
assert(select('#',actor:MeleeWarpAdjacentToTarget(target))==0)
check()
)";
    }
};
} // namespace unitmelee
