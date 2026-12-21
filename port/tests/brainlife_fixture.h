#pragma once
#include "float_fixture.h"
#include <string>

namespace brainlife {
using U=std::uint32_t;
inline const char* Argument(U i) {
    const char* args[]{nullptr,"","AI_Skirmish","another-argument-of-ample-length"};
    return args[i%4];
}
inline bool Human(U i) { return (i/4)%2; }
inline const char* init=R"(
result=''
local function record(text) result=result..text..'/' end
local b={
    OnCreateAI=function(self,txt) record('AI-'..txt) end,
    OnCreateHuman=function(self,txt) record('Human-'..txt) end,
    OnSpawnPreBuiltUnits=function(self) record('spawn') end,
    marker='brain'
}
local p={marker='personality'}
b.__index=b
p.__index=p
if i%3==2 then
    setmetatable(b,{__call=function(proto)
        record('call')
        return setmetatable({marker='generated'},proto)
    end})
end
if i%7==5 then b.OnSpawnPreBuiltUnits=false end
local function template(name)
    local t={name,'quiet or talkative depending on template '..i}
    for j=3,33 do t[j]={i*4+j*.25,-i*4-j*.5} end
    t[18]={}
    t[27]={}
    for j=1,i%6 do t[18][j]='structure_'..j end
    for j=1,(i*3)%(i%6+1) do t[27][j]='favourite-unit-type-'..j end
    return t
end
local function templates()
    if i==0 then
        -- Values in the supplied AverageJoe template.
        local t={'AverageJoe','None',{50,100},{1,1}}
        for j=5,33 do t[j]={0,1} end
        t[18]={} t[27]={}
        return {t}
    end
    if i%11==1 then return nil end
    local list={false,{},template('Other'),{'AverageJoe'}}
    if i%11==2 then return list end
    list[5]=template(i%2==0 and 'aVeragEjOE' or 'AverageJoe')
    list[6]=template('AverageJoe')
    return list
end
function import(name)
    if name=='/lua/sim/aibrain.lua' then
        record('a')
        if i%9==4 then return {} end
        return {AIBrain=b}
    elseif name=='/lua/ai/aipersonality.lua' then
        record('p')
        local fields={AIPersonalityTemplate=templates()}
        if i%9~=5 then fields.AIPersonality=p end
        return fields
    end
    error(name)
end
function report()
    record(brain.marker or 'fallback')
    record(personality.marker or 'fallback')
end
)";
inline void Show(U value) { std::printf("%x,",value); }
inline void Text(const char* v) { std::printf("[%s]",v); }
template<class System> int Cases(int argc,char** argv) {
    U n=argc>1 ? unsigned(std::atoi(argv[1])):192;
    System::Defaults();
    for (U i=0;i<n;++i) {
        System world(i);
        world.Trace();
        world.Destroy(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace brainlife
