#pragma once
#include "freshproduction_fixture.h"
#include "aimarker_fixture.h"

namespace scenariolua {
using namespace freshproduction;

struct Trial : Plan {
    U kind,tick;
    std::string probe;
    explicit Trial(U i) : Plan(i,false,nullptr),kind(i%11) {
        tick=i%2 ? i*2654435761u : i/2;
        count=1+i%4;
        focusArmy=i%5 ? (i/5)%count : ~0u;
        for (U j=0;j<count;++j) {
            std::string setup="setup"+std::to_string(j);
            teamOptions+=setup+".Civilian=nil "+setup+".AIPersonality=nil "+setup+".Human=true\n";
        }
        if (i%3) teamOptions+="setup0.Human=nil setup0.AIPersonality='AverageJoe'\n";
        probe="local k='"+std::string(aimarker::Labels[kind])+"' local n="+std::to_string(i)+R"lua(
elapsed=GetGameTimeSeconds()
__blueprints=__blueprints or {}
if math.mod(n,2)==0 then __blueprints[0]={BlueprintId='cached'} end
local maker=GetUnitBlueprintByName('FaCtOrY')
local tank=GetUnitBlueprintByName('tank')
assert(maker and tank and maker==GetUnitBlueprintByName('factory'))
assert(select('#',GetUnitBlueprintByName('missing'))==1)
assert(GetUnitBlueprintByName('unknown')==nil and GetUnitBlueprintByName(42)==nil)
result=result..'/'..maker.BlueprintId..'/'..tank.BlueprintId
local t=ListArmies()
local focus=GetFocusArmy()
assert(focus==(math.mod(n,5)==0 and -1 or math.mod(math.floor(n/5),table.getn(t))+1))
result=result..'/'..focus..'/'..table.getn(t)
assert(t[1]=='ARMY_1' and ListArmies()~=t)
assert(GetArmyBrain(41)==nil and GetArmyBrain('MISSING')==nil)
for index,name in pairs(t) do
    local b=GetArmyBrain(name)
    assert(b and b==brains[index] and b==GetArmyBrain(index))
    function b:OnCreateHuman(plans) result=result..'H'..self.who..plans end
    function b:OnCreateAI(plans) result=result..'A'..self.who..plans end
    function b:OnSpawnPreBuiltUnits() result=result..'P'..self.who end
    if math.mod(n+index,2)==0 then
        SetArmyStart(name,n*.5,'-3.25')
    else
        GenerateArmyStart(index)
    end
    local plans={'command plan for army '..name,42.75,false,{}}
    SetArmyPlans(index,plans[math.mod(n+index,5)+1])
    InitializeArmyAI(name)
    ArmyInitializePrebuiltUnits(index)
end
local function find(x,z)
    local p=GetClosestMarker(k,{x,-90,z})
    result=result..'/'..p[1]..','..p[2]..','..p[3]
end
find(2,3)
for j=1,math.mod(n,41)+1 do
    AddMarker(k,{math.mod(j*17,31),j/4,math.mod(j*7,5)},'test marker number '..j)
end
find(0,0) find(13.25,3) find(50,-4)
function childMarker() find(13.25,3) end
for j=1,math.mod(n,31) do Random() end
r0=Random()
r1=Random(n+1)
r2=Random(-n-9.5,7.75)
r3=Random(1,1)
r4=Random(n-90,-n)
r5=Random('-7')
r6=Random(18,nil)
r7=Random(0,1,n)
r8=Random(-2147483648,2147483648)
r9=Random()
for j=1,math.mod(n,19)+1 do
    local q=GenerateRandomOrientation()
    assert(q[1]==q.x and q[2]==q.y and q[3]==q.z)
    q1,q2,q3,q4=q[1],q[2],q[3],q[4]
end
local flag=math.mod(n,6)
if flag==0 then SetSkirmishLandMap(false)
elseif flag==1 then SetSkirmishAmphibiousMap(false)
elseif flag==2 then SetSkirmishResearchNotRequired(true)
elseif flag==3 then SetSkirmishLandMap(nil) SetSkirmishAmphibiousMap() SetSkirmishResearchNotRequired()
elseif flag==4 then SetSkirmishLandMap(false) SetSkirmishLandMap(0) SetSkirmishAmphibiousMap('') end
-- Set a known nonempty area before probing invalid and clipped inputs.
SetPlayableRect(2,3,23,24)
local which=math.mod(n,9)
if which==0 then SetPlayableRect(n/40+.75,5.9,32.5,48)
elseif which==1 then SetPlayableRect('-9.5','3.7','41','99999')
elseif which==2 then SetPlayableRect(1,2,1,3)
elseif which==3 then SetPlayableRect(17,16,10,2)
elseif which==4 then SetPlayableRect(1,1,50)
elseif which==5 then SetPlayableRect(nil,false,13,23)
elseif which==6 then SetPlayableRect(2147483648,-2147483648,7,9)
elseif which==7 then SetPlayableRect(1,'not a number',19,25,42)
else assert(SetPlayableRect(3,4,99999,99999)==nil) end
)lua";
    }
};
} // namespace scenariolua
