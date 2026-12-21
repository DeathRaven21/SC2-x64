#pragma once
#include "freshproduction_fixture.h"

namespace armyinitlua {
using namespace freshproduction;
static bool skip;
struct Trial : Plan {
    std::string probe,add,remove;
    explicit Trial(U i) : Plan(i,false,nullptr) {
        skip=i&1;
        count=2+i%3;
        for (U j=1;j<count;++j) {
            auto s="setup"+std::to_string(j);
            teamOptions+=s+".Civilian="+(j==1 && (i&2) ? "true":"nil")+" "+s+".AIPersonality=nil "+s+".Human=true\n";
        }
        callbacks+="\nfunction unit:OnCreate() actor=self result=result..'C' end\n";
        probe="local n="+std::to_string(i)+R"lua(
local function mark(b)
    assert(type(b)=='boolean')
    if b then result=result..'1' else result=result..'0' end
end
mark(ShouldCreateInitialArmyUnits())
local function check(a,b)
    mark(IsAlly(a,b)) mark(IsEnemy(a,b)) mark(IsNeutral(a,b))
end
local kinds={'Ally','Neutral','Enemy'}
for j,b in pairs(brains) do
    mark(ArmyIsCivilian(j))
    local v={false,true,0,'',nil}
    SetAlliedVictory('ARMY_'..j,v[1+math.mod(j+n,5)])
    mark(b.RequestingAlliedVictory)
    SetArmyEconomy(j,n-j,j/4,'-3.25')
    SetArmyEconomy('ARMY_'..j,nil,-n/2)
    check(1,j)
    if j~=1 then
        SetAlliance('ARMY_1',j,kinds[1+math.mod(n+j,3)])
        check(1,j) check(j,1)
        SetAllianceOneWay(j,1,kinds[1+math.mod(n+j+1,3)])
        check(1,j) check(j,1)
    end
end
if ShouldCreateInitialArmyUnits() then
    local u=CreateInitialArmyUnit('ARMY_1','tank')
    assert(u and u==actor)
end
)lua";
        auto category=i%3 ? "MOBILE":"LAND";
        add=std::string("AddBuildRestriction('ARMY_1',categories.")+category+")";
        remove=std::string("RemoveBuildRestriction(1,categories.")+category+")";
    }
};
} // namespace armyinitlua
