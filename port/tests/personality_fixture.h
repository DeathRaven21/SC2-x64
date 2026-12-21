#pragma once
#include "float_fixture.h"
#include <string>

namespace personality {
using U=std::uint32_t;
inline float Weight(U i) {
    constexpr float values[]{0.f,.25f,.5f,.75f,1.f,-1.f,3.125f,.17f,.8748f};
    return values[i%9];
}
inline const char* init=R"(
local b,p={},{}
b.__index=b p.__index=p
local t={'AverageJoe','a lengthy name for conversations '..i}
for j=3,33 do t[j]={i*.374+j*3.625,-(i-j)*.576} end
t[18]={} t[27]={}
for j=1,i%6 do t[18][j]='test-structure-name-'..j end
for j=1,(i*3)%(i%6+1) do t[27][j]='unit-'..j end
function import(k)
    if k=='/lua/ai/aipersonality.lua' then return {AIPersonality=p,AIPersonalityTemplate={t}} end
    if k=='/lua/sim/aibrain.lua' then return {AIBrain=b} end
    error(k)
end
)";
inline const char* probe=R"(
local m=moho.aipersonality_methods
local methods={
    'GetPersonalityName','GetChatPersonality','GetDifficulty',
    'AdjustDelay','GetArmySize','GetPlatoonSize',
    'GetAttackFrequency','GetRepeatAttackFrequency','GetCounterForces',
    'GetIntelGathering','GetCoordinatedAttacks','GetExpansionDriven',
    'GetTechAdvancement','GetUpgradesDriven','GetDefenseDriven',
    'GetEconomyDriven','GetFactoryTycoon','GetIntelBuildingTycoon',
    'GetSuperWeaponTendency','GetFavouriteStructures','GetAirUnitsEmphasis',
    'GetTankUnitsEmphasis','GetBotUnitsEmphasis','GetSeaUnitsEmphasis',
    'GetSpecialtyForcesEmphasis','GetSupportUnitsEmphasis','GetDirectDamageEmphasis',
    'GetInDirectDamageEmphasis','GetFavouriteUnits','GetSurvivalEmphasis',
    'GetTeamSupport','GetFormationUse','GetTargetSpread',
    'GetQuittingTendency','GetChatFrequency',
}
local insert=table.insert
result=''
table.insert=function(t,n,s)
    result=result..n..'='..tostring(s)..'/'
    return insert(t,n,s)
end
local count=0
local function save(v)
    if type(v)=='table' then
        result=result..'['..table.concat(v,',')..']'
    elseif type(v)=='string' then
        result=result..'['..v..']'
    else
        assert(type(v)=='number')
        count=count+1
        _G['value'..count]=v
    end
end
for _,name in ipairs(methods) do save(m[name](owner,i-31.25,i%9-4.125)) end
table.insert=insert
save(m.AdjustDelay(owner,'7.5','-3'))
save(m.AdjustDelay(owner,1,3))
save(m.AdjustDelay(owner,-11,1))
save(m.AdjustDelay(owner,12345678,12344))
save(m.AdjustDelay(owner,nil,true))
save(m.AdjustDelay(owner))
assert(count==37)
)";
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Driver world(i);
        world.RunProbe();
        for (U j=1;j<=37;++j) {
            auto key="value"+std::to_string(j);
            std::printf("%08x,",world.Number(key.c_str()));
        }
        world.Expire();
    }
    return 0;
}
}
