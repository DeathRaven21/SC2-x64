#pragma once
#include "freshproduction_fixture.h"

namespace entityquery {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    explicit Trial(U i):Plan(i,false,nullptr) {
        x+=float(i%4)*.125f;
        z+=float(i%9)*.0625f;
        spawnHeight=float(i%13)*.375f;
        callbacks+="\nfunction unit:OnCreate() actor=self end\n";
        probe=R"(
local e=entity_methods
local p=e.GetPosition(actor)
local function show(c)
    result=result..'/'..c[1]..','..c[2]..','..c[3]
end
show(p)
p[1]=-20 p.y=74 p[3]=-8 rawset(p,'extra',21)
local other=e.GetPosition(actor)
assert(p==other and other.extra==21)
show(p)
result=result..' h'..e.GetHeading(actor)..','..e.GetHeading(actor,nil)
local empty={}
assert(e.GetHeading(empty)==empty)
local q=e.GetOrientation(actor)
show(q)
result=result..','..q[4]
assert(e.GetOrientation(actor)~=q)
for _,bone in ipairs({-2,-1,'-2','missing',false,0,3.875}) do
    local v=e.GetPosition(actor,bone)
    assert(v~=p)
    show(v)
    result=result..','..e.GetHeading(actor,bone)
end
show(e.GetPosition(actor,nil))
show(e.GetPosition({}))
assert(e.GetBlueprint({})==nil)
__blueprints=__blueprints or {}
)";
        if (!(i&1)) probe+="__blueprints[0]={BlueprintId='cached'}\n";
        probe+=R"(
local bp=e.GetBlueprint(actor)
assert(bp and bp==GetBlueprint(actor) and bp==e.GetBlueprint(actor))
result=result..'/'..bp.BlueprintId
)";
    }
    bool Rotated() const { return bool((order-123)&2); }
};
} // namespace entityquery
