#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace armycreate {
using U=std::uint32_t;
inline void Require(bool b) { if (!b) std::abort(); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
inline void Show(U value) { std::printf("%x ",value); }
inline void Name(const char* value) { std::printf("[%s] ",value); }
inline constexpr const char* palette=R"(
GameColors={
    PlayerColors={'ffeebb01','ffccbb22','ff998833'},
    SecondaryPlayerColors={'ff22eb11','ff551288','ff019943'},
    ArmyColors={'ff1b1426','ff111122','ffaabbbb'},
    CivilianArmyColor='ff454545'
}
)";
inline constexpr const char* scripts=R"(
local t={'AverageJoe','None'}
for j=3,33 do t[j]={0,1} end
t[18]={} t[27]={}
local b,p,s={},{},{}
b.__index=b p.__index=p s.__index=s
creates=0
function s:OnCreate(ai) creates=creates+1 end
function import(k)
    if k=='/lua/ai/aipersonality.lua' then
        return {AIPersonality=p,AIPersonalityTemplate={t}}
    elseif k=='/lua/sim/aibrain.lua' then return {AIBrain=b}
    elseif k=='/lua/ai/platoon.lua' then return {Platoon=s}
    elseif k=='/lua/sim/Research.lua' then return {ResearchDefinitions=definitions}
    elseif k=='/abilities/global_abilities.bp' then return {GlobalAbilities=globals} end
end
)";
struct Sample {
    U id,width,height,index,seed,mask;
    bool focus;
    explicit Sample(U i):id(i),width(64u<<(i%7)),height(64u<<(i%3)),index(i%4),
        seed(i*4943+671),mask(0x41u<<(i%20)),focus(i%5<3) {}
    std::string Fields(U i) const {
        std::string code="setup={ArmyName='ARMY_"+std::to_string(i+1)+"',PlayerName='Local "+
                         std::to_string(id)+"',Faction="+std::to_string(i%3+1)+
                         ",ArmyColor="+std::to_string(id%3)+",PlayerColor="+std::to_string((id+1)%3);
        if (i%2) code+=",Human=true"; else code+=",AIPersonality='AverageJoe'";
        if (id%6==1) code+=",Civilian=true";
        return code+"}\n";
    }
    std::string Init() const {
        const char* caps[]{"nil","'0'","'400'","'not a number'","0","312","' 650'", "2000.875"};
        const char* delays[]{"nil","'Off'","'5'","'10'","'20'","'7'","5"};
        std::string code=scripts;
        code+=Fields(index);
        code+="options={InitialEnergy="+std::to_string(103+id)+",InitialMass='211.5',InitialResearch=39,"
              "FogOfWar='"+std::string(id%3 ? "explored":"none")+"',UnitCap="+caps[id%8]+
              ",NoRushOption="+delays[(id/2)%7]+"}\n";
        code+="ScenarioInfo={}\n";
        if (id%3) code+="ScenarioInfo.pathcap_land=923.75 ScenarioInfo.pathcap_both=-19.9\n";
        if (id%4) code+="ScenarioInfo.pathcap_sea='3001' ScenarioInfo.norushradius=25.5\n";
        if (id%5) code+="ScenarioInfo['norushoffsetX_'..setup.ArmyName]=-41.125\n";
        if (id%6) code+="ScenarioInfo['norushoffsetY_'..setup.ArmyName]=13.5\n";
        code+=id%3 ? "definitions={test={},tier2={Modifiers={}}}\n":"definitions={}\n";
        code+="globals={[setup.ArmyName]={empty={},power={Blueprint='power',InitialUses=3,MaxUses=8}}}\n";
        return code;
    }
};
} // namespace armycreate
