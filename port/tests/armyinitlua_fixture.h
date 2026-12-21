#pragma once
#include "freshproduction_fixture.h"

namespace armyinitlua {
using namespace freshproduction;
static bool skip;
struct Trial : Plan {
    std::string probe,add,remove,configure;
    U pattern;
    float Active(U j) const { return (pattern+j)&1u ? -1.f:0.f; }
    float Bonus(U j) const { return (int((pattern+j)%21)-10)*0.25f; }
    explicit Trial(U i) : Plan(i,false,nullptr),pattern(i) {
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
    local m=n+j-1
    local expected=0
    if math.mod(m,2)==1 then expected=(math.mod(m,21)-10)*0.25 end
    assert(ArmyGetHandicap(j)==expected and ArmyGetHandicap('ARMY_'..j)==expected)
    local factions={-3.75,'2.75',false,4294967296,2147483648,1e30,1}
    local colors={'1.75',2.25,0,false}
    SetArmyFactionIndex('ARMY_'..j,factions[1+math.mod(m,8)])
    SetArmyColorIndex(j,colors[1+math.mod(m,5)])
    local v={false,true,0,'',nil}
    SetIgnorePlayableRect(j,v[1+math.mod(j+n,5)])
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
        configure="local n="+std::to_string(i)+R"lua(
local function none(...) assert(select('#',...)==0) end
local opts={true,false,0,'',nil}
for j in pairs(brains) do
    local army='ARMY_'..j
    local m=n+j
    local mode=math.mod(m,9)
    if mode==0 then
        none(SetArmyColor(j,'ff2222f1','001122ff','0x00aa00bb'))
    elseif mode==1 then
        none(SetArmyColor(army,255,15,192))
    else
        local c={m-67.25, '512.5', -23.25, 1.5, 255.99, 256, m, -1, 17, 11}
        if math.mod(n,4)==1 then c[1]=1e30 c[6]=false c[7]='invalid' end
        none(SetArmyColor(army,unpack(c,1,mode+2)))
    end
    if mode~=0 then
        none(SetArmyAIPersonality(army,mode==1 and 'Rush' or 'Long personality '..m))
    end
    none(SetArmyAIPersonality(j,''))
    none(SetArmyShowScore(army,opts[1+math.mod(m,5)]))
    none(ArmySetIgnoreWaterBuildCap(j,opts[1+math.mod(m+2,5)]))
    if math.mod(m,2)==1 then none(RestrictEscapePods(army)) end
    none(SetUIBuildRestrictions(army,mode<4 and categories.MOBILE or categories.STRUCTURE))
    local allowed=OkayToMessWithArmy(j)
    assert(type(allowed)=='boolean')
    result=result..'/'..tostring(allowed)
    assert(OkayToMessWithArmy(army)==allowed)
end
none(UnlockAllResearch(1))
none(UnlockAllUnitsNoResearch('ARMY_1'))
)lua";
        auto category=i%3 ? "MOBILE":"LAND";
        add=std::string("AddBuildRestriction('ARMY_1',categories.")+category+")";
        remove=std::string("RemoveBuildRestriction(1,categories.")+category+")";
    }
};
} // namespace armyinitlua
