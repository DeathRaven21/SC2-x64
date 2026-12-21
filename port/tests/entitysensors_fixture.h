#pragma once
#include "freshproduction_fixture.h"

namespace entitysensors {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe,finish;
    const char* missing=R"lua(
local e=moho.entity_methods
e.SetIntelPersistenceDelay(actor,'Jammer',3.5)
assert(e.GetIntelPersistenceDelay(actor,'Jammer')==0)
)lua";
    explicit Trial(U i) : Plan(i,false,nullptr) {
        if (i%4) records.insert(records.rfind("Defense="),R"lua(
 Intel={VisionRadius=7,WaterVisionRadius=3,RadarRadius=10,SonarRadius=6,OmniRadius=4,
        Cloak=true,RadarStealth=true,SonarStealth=true,
        RadarStealthFieldRadius=7,SonarStealthFieldRadius=3,CloakFieldRadius=2},
)lua");
        callbacks+="\nfunction unit:OnCreate() actor=self end\n";
        probe="n="+std::to_string(i)+R"lua(
local e=moho.entity_methods
for _,t in {moho.unit_methods,moho.projectile_methods,moho.prop_methods} do
    assert(t[1]==e and t[2]==nil)
end
local u=CreateInitialArmyUnit(1,'tank')
assert(u and actor==u and not u:GetDevText() and u:GetUnitId()=='tank')
local text={'',n,'test label',string.rep('x',n+17),'abc\000def'}
u:SetCustomName(text[math.mod(n,5)+1])
u:SetDevText(text[math.mod(n+2,5)+1])
result=result..'/'..u:GetUnitId()..'/'..(u:GetDevText() or 'nil')
types={'None','Vision','WaterVision','Radar','Sonar','Omni','RadarStealthField','SonarStealthField',
       'CloakField','Jammer','Spoof','Cloak','RadarStealth','SonarStealth'}
function sample(k)
    result=result..'/'..e.GetIntelRadius(u,k)..(e.IsIntelEnabled(u,k) and '+' or '-')
end
for j,k in types do
    sample(k)
    local delay={n/16+.625,-1,'3.5',false,0,'bad'}
    e.SetIntelPersistenceDelay(u,k,delay[math.mod(n+j,7)+1])
    result=result..'/'..e.GetIntelPersistenceDelay(u,k)
    local x=math.mod(n+j,22)
    local radius={x+.75,-x,'4.5',false,0}
    if math.mod(n+j,2)==1 then e.EnableIntel(u,k) end
    e.SetIntelRadius(u,k,radius[math.mod(n+j,6)+1])
    sample(k)
    if math.mod(n+j,3)==0 then e.DisableIntel(u,k) else e.EnableIntel(u,k) end
    sample(k)
end
)lua";
        finish=R"lua(
local e=moho.entity_methods
for j,k in types do
    e.DisableIntel(actor,k)
    sample(k)
    result=result..'/'..e.GetIntelPersistenceDelay(actor,k)
    e.SetIntelPersistenceDelay(actor,k,0)
end
actor:SetDevText('')
assert(actor:GetDevText()==nil)
)lua";
    }
};
} // namespace entitysensors
