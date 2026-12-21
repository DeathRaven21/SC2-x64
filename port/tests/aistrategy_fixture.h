#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace strategy {
using skirmres::Value;
using skirmres::Bits;
using skirmres::U;
constexpr const char* init=R"lua(
__blueprints={} brain={} other={} troop={} generated={tag="plan"}
setmetatable(brain,{__index=moho.aibrain_methods})
setmetatable(other,{__index=moho.aibrain_methods})
function exercise(i)
    local v=({-3.875,5.625,"-2.75",false,0,2^32,-2^32,false})[i%8+1]
    local r=({false,true,0,"false",nil})[i%5+1]
    local q=({"Strongest","Weakest","ESKIRMISHTARGPREF_Weakest"})[i%3+1]
    local key=({"Defense","LandUnits","ESKIRMISHRES_AirUnits","Artillery","All","Expansion","Slush"})[i%7+1]
    local res=({"ENERGY","MASS","ECON_MASS","ECON_RESEARCH"})[math.floor(i/7)%4+1]
    local a,b,c
    if i%3==0 then
        a=brain:StrategicManagerSetDifficultyLevel(v,"LEVEL")
        b=brain:StrategicManagerSetTargPref(q,"PREF")
        c=brain:StrategicManagerSetNeedRadar(r,"RADAR")
    else
        a=brain:StrategicManagerSetDifficultyLevel(v)
        b=brain:StrategicManagerSetTargPref(q)
        c=brain:StrategicManagerSetNeedRadar(r)
    end
    local d=brain:GetStrategicArchetypeBlueprint()
    result=tostring(a).."/"..tostring(b).."/"..tostring(c).."/"..d.tag
    local function noresults(...) assert(select("#",...)==0) end
    noresults(brain:SetUseAlternateBehaviors(({0,true,false,nil})[i%4+1]))
    noresults(brain:AddResourceManagerType(key,res,(i%15)*0.125,i+32.25))
    noresults(brain:AddResourceManagerType(key,res,2,100))
    noresults(brain:SetResourceCap(key,res,i%43-2.25))
    noresults(brain:SkirmishUnitVeterancyIncrease(troop))
    noresults(other:SkirmishUnitVeterancyIncrease(troop))
    if i%17==0 then noresults(brain:PrintResourceData()) end
end
)lua";

template<class Trial> int Cases(int argc,char** argv) {
    Trial t;
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        t.Prepare(i);
        auto text=t.Exercise(i);
        std::printf("%u [%s] ",i,text.c_str());
        t.Dump(i);
        std::puts("");
    }
    return 0;
}
} // namespace strategy
