#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace armytrigger {
using U=uint32_t;
constexpr const char* names[]{"uA","uB","uC","another_long_unit_blueprint"};
constexpr U ordinals[]{7,33,79,230};
constexpr const char* init=R"lua(
local ai=moho.aibrain_methods
brain=setmetatable({},{__index=ai})
other=setmetatable({},{__index=ai})
local ops={"GreaterThan","GreaterThanOrEqual","LessThan","LessThanOrEqual"}
local set,remove=ai.SetArmyStatsTrigger,ai.RemoveArmyStatsTrigger
local function ontrigger(self,name)
    assert(self==brain)
    result=result.."|"..name
    if name=="First" then
        self:SetArmyStatsTrigger("Index","Again","GreaterThanOrEqual",-9,nil)
        self:RemoveArmyStatsTrigger("Index","Second")
    end
    return "unused"
end
function step(i)
    brain.OnStatsTrigger=i%13~=2 and ontrigger or nil
    local v=i%13-6
    brain:SetArmyStat("Index",v)
    local blue=brain:GetArmyStat("Units",17).Children[1].Blueprints
    assert(type(blue.uA)=="string" and not brain:GetArmyStat("Units",42).Blueprints)
    result=table.concat({i,blue.uA,blue.uB,blue.uC,blue.another_long_unit_blueprint}," ")
    set(brain,"Not_Present","Empty","GreaterThan",-8)
    set(brain,"Index","First","GreaterThanOrEqual",-6)
    set(brain,"Units_Active","Second","LessThan",1000000,even)
    set(brain,"Index","Third","LessThan",7)
    set(brain,"Index","Discarded","LessThan",7)
    assert(select("#",remove(brain,"unrelated_key","dIscaRded"))==0)
    local n=1+i%11
    for j=1,n do
        local name=j==1 and "Multiple Long Conditions" or "muLTiple long condiTions"
        if j%3==0 then set(brain,"Units_Active",name,"GreaterThan",-1e6,even)
        else set(brain,"Index",name,"LessThanOrEqual",j==n and i%7 or 99) end
    end
    for j=1,4 do
        local key=ops[j]
        local k=i%5
        if k==0 then set(brain,"Index",key,key,v)
        elseif k==1 then set(brain,"Index",key,key,v-1)
        elseif k==2 then set(brain,"Rating",key,key,(i%9-4)*0.25)
        elseif k==3 then set(brain,"Text",key,key,0,nil)
        else set(brain,"Units_Active",key,key,i%7,odd) end
    end
    assert(select("#",set(brain,"Index","NoThreshold","LessThanOrEqual"))==0)
end
function clear()
    for _,key in ipairs(ops) do remove(brain,"unused",key) end
    remove(brain,"unused","multiple LONG CONDITIONS")
    remove(brain,"unused","NoThreshold")
    remove(brain,"unused","Empty")
end
)lua";

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    const U count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (U i=0;i<count;++i) {
        float f=float(int(i%9)-4)*.25f;
        if (i%17==7) f=floats::FromBits(0x7fc01000);
        d.Prepare(f,i%2 ? "-0.1250" : "2.5e+000000000000000001");
        for (U j=0;j<4;++j) d.Add(j,float(int((i*13+j*7)%19)-9)*.25f);
        d.Query();
        d.Execute("step("+std::to_string(i)+")");
        d.Snapshot();
        d.Poll();
        d.Snapshot();
        d.Poll();
        d.Execute("clear()");
        d.Finish();
    }
    d.Removal();
    return 0;
}
} // namespace armytrigger
