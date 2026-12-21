#pragma once
#include "influence_fixture.h"

namespace skirmboot {
using namespace influence;
constexpr U side=64;
struct Trial {
    U i;
    bool Allied() const { return i%3==0; }
    bool Fog(U j) const { return ((i+j)/2)%2; }
    U Count(U type) const { return i%11==0 ? 0u:(type==1 ? i%6:(type+i)%3); }
    Point Marker(U type,U n) const {
        return {float(9+type),float(7+n)*.5f,float(23+type+n)};
    }
    U First() const { return (i/3)%2; }
    bool Water() const { return i%2; }
    U Groups() const { return i%4; }
    float Energy(U j) const { return float((j+1)*i+12)*.25f; }
    float Mass(U j) const { return float((j+2)*i+7)*.5f; }
};
constexpr const char* names[]{"alpha","BETA","alpha"};
constexpr const char* replies[][2]{{"alpha","alpha"},{"beta","BETA"},{"Gamma","unused"},{"alpha","BETA"}};
struct EconomyItem { U key; float cap,percent,energyCap,energy; };
constexpr EconomyItem items[]{{0,40,.25f,200,.625f},{9,0,1,0,1},{3,20,.5f,9,.0625f}};
inline void Terrain(std::uint16_t* data) {
    for (U i=0;i<(side+1)*(side+1);++i) data[i]=std::uint16_t(17*(i%(side+1))+127*(i/(side+1)));
}
inline const char* init=R"(
local t={'AverageJoe','None'}
for j=3,33 do t[j]={0,1} end
t[18]={} t[27]={}
local b,p={},{}
b.__index=b p.__index=p
result=''
function import(k)
    if k=='/lua/ai/aipersonality.lua' then return {AIPersonality=p,AIPersonalityTemplate={t}} end
    if k=='/lua/sim/aibrain.lua' then return {AIBrain=b} end
    if k=='/lua/AI/BuildingTemplates.lua' then
        result=result..'B'
        return {BuildingIdToType={abc='building'},BuildingTypeToId={}}
    end
    if k=='/lua/ai/skirmish/NeuralNetData.lua' then
        result=result..'N'
        return {}
    end
    error(k)
end
function begin()
    local before=moho.aibrain_methods.CreateStrategicManager(brain,[[Plan\AI]])
    result=result..type(before)
end
)";
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):192;
    for (U i=0;i<n;++i) {
        Trial t{i};
        U first=t.First(),next=1-first;
        Driver d(t);
        d.Start(first);
        d.Start(next);
        d.Compare();
        d.Close(first);
        d.Finish(next);
        d.Close(next);
        d.End();
        std::puts("");
    }
    return 0;
}
} // namespace skirmboot
