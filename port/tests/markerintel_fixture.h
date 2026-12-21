#pragma once
#include "freshproduction_fixture.h"

namespace markerintel {
using namespace freshproduction;
struct Trial : Plan {
    std::string create,probe;
    explicit Trial(U i) : Plan(i,false,nullptr) {
        create="n="+std::to_string(i)+R"lua(
local function spawn()
    local t=setmetatable({},{__index=moho.entity_methods})
    return _c_CreateEntity(t,{Army=1})
end
marker=spawn()
blank=spawn()
)lua";
        probe=R"lua(
local types={'Vision','WaterVision','Radar','Sonar','Omni','RadarStealthField',
    'SonarStealthField','CloakField','Jammer','Spoof','Cloak','RadarStealth','SonarStealth'}
local function mod(a,b) return math.mod(a,b) end
local army=mod(n,2)==1 and 1 or 'ARMY_1'
-- Exercise first allocation, repeated sensor replacement and shared
-- display words. Omitting a radius differs from an explicit zero.
for i=1,13 do
    local kind=types[mod(n+i,13)+1]
    local r=mod(3*n+i,8)+.75
    local arg=mod(n+i,7)
    if arg==0 then marker:InitIntel(army,kind)
    elseif arg==1 then marker:InitIntel(army,kind,0)
    elseif arg==2 then marker:InitIntel(army,kind,r,true)
    elseif arg==3 then marker:InitIntel(army,kind,'5.5')
    elseif arg==4 then marker:InitIntel(army,kind,false)
    else marker:InitIntel(army,kind,r) end
end
for i,kind in types do
    local function sample()
        result=result..'/'..marker:GetIntelRadius(kind)..(marker:IsIntelEnabled(kind) and '+' or '-')
    end
    sample()
    marker:EnableIntel(kind)
    sample()
    local k=mod(n+i,5)
    if k==0 then marker:InitIntel(army,kind,0)
    elseif k==1 then marker:InitIntel(army,kind,mod(n,6)+2.1)
    elseif k==2 then marker:DisableIntel(kind)
    elseif k==3 then marker:InitIntel(army,kind) end
    sample()
end
blank:InitIntel(army,types[mod(n,8)+1],0.75)
)lua";
    }
};
} // namespace markerintel
