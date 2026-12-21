#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aibrainlua {
constexpr const char* init=R"lua(
__blueprints={}
brain={} other={} generated={name="blueprint"}
local ai=moho.aibrain_methods
setmetatable(brain,{__index=ai})
setmetatable(other,{__index=ai})
function describe(t)
    if type(t)~="table" then return tostring(t) end
    local ret=tostring(t.Name).."="..tostring(t.Value).."("..tostring(t.Type)..")"
    if t.Children then
        for _,v in ipairs(t.Children) do ret=ret.."["..describe(v).."]" end
    end
    return ret
end
function sample(k)
    local plan=({"","plan","new plan of attack for the unit",true,5,{}})[k%6+1]
    local win=({"end","new condition value","",false,37})[k%5+1]
    local p=brain:SetCurrentPlan(plan)
    local w=brain:SetVictoryCondition(win)
    local enemy=k%3~=0 and other or nil
    local set=brain:SetCurrentEnemy(enemy)
    local current=brain:GetCurrentEnemy()
    local bp=brain:GetUnitBlueprint("EXAMPLE\\ABC_Unit.BP")
    local path=({"score","score_blue","score_red","points","total","a_longer_name_for_stat"})[k%6+1]
    local d=((k*1237)%64-32)*1.75
    if k%7==2 then d="15" elseif k%7==4 then d=false end
    if k%4==0 then brain:SetArmyStat(path,d)
    elseif k%4==1 then brain:AddArmyStat(path,d)
    elseif k%4==2 then brain:SetGreaterOf(path,d)
    else brain:SetArmyStat(path,d) brain:AddArmyStat(path,3.25) end
    local got=brain:GetArmyStat(path,0)
    assert(brain:GetArmyStat(path,false)==false)
    assert(brain:GetArmyStat(path,"7")=="7")
    assert(brain:GetArmyStat(path,nil)==nil)
    local bad=brain:GetArmyStat(path,d)
    local absent=brain:GetArmyStat(path)
    local category=k%2==0 and even or odd
    result=table.concat({
      tostring(brain:IsOpponentAIRunning()),brain:GetArmyIndex(),brain:GetFactionIndex(),
      tostring(p==plan),type(w),tostring(w),tostring(brain:GetPersonality()==other),
      tostring(set==enemy),tostring(current==other),tostring(bp==generated),
      describe(got),describe(bad),describe(absent),describe(brain:GetArmyStat("score",99.75)),
      brain:GetBlueprintStat("Units_Active",category),brain:GetBlueprintStat("missing",category),
      brain:GetCurrentUnits(category)
    }," ")
end
)lua";

inline constexpr const char* failures[]{
    "local ok,msg=pcall(requireBrain,{}); assert(not ok and string.find(msg,'Expected a game object.',1,true))",
    "local ok,msg=pcall(requireBrain,wrong); assert(not ok and string.find(msg,'Incorrect type of game object.',1,true))",
    "local ok,msg=pcall(requireBrain,wrong); assert(not ok and string.find(msg,'Game object has been destroyed',1,true))"
};

template<class Driver> int Run(int argc,char** argv) {
    Driver engine;
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])) : 1024;
    for (unsigned i=0;i<n;++i) engine.Step(i);
    return 0;
}
} // namespace aibrainlua
