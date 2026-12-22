#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace platoonformationlua {
using U=std::uint32_t;
constexpr U count=48;
constexpr const char* ids[]={"tank","arty","bomber","scout"};
inline constexpr const char* init=R"lua(
local proto={}
proto.__index=proto
function proto:OnCreate(plan) self.plan=plan end
function import(path)
    assert(path=="/lua/ai/platoon.lua")
    return {Platoon=proto}
end
local function flag(x) return x and "1" or "0" end
function sample(i)
    local prefix=({"","land","LAND","LandGroup","LandGroupX","LandGroupXX","sea"})[1+i%7]
    local first=({"tank","ARTY",mobile,all,"absent"})[1+i%5]
    local size=({.3,.5,1,1.25,1.5,2,0,-1})[1+i%8]
    local radius=({0,5,-8,15,.5,3,100})[1+math.floor(i/3)%7]
    local center={1.5,75,-1}
    local spec={"LandGroupX","AttackPlan",
        {first,i%9,(math.floor(i/5)%8)-1,"Attack","Wedge formation with support"},
        false,{mobile,(i%4)-1,(i%9)-1,"GUARD","Line"},
        {"Tank",0,6,"Attack","ignored"},{"absent",0,3,"Support","None"}}
    if i%19==7 then spec={"LandGroupX","Fractional",{first,2.75,6.875,"Artillery","Stack"}} end
    if i%23==8 then size="1.25" end
    if i%13==0 then spec={"LandGroupX","Large",{all,10,21,"Unassigned","Wide"}} end
    if i%17==4 then spec={"LandGroupX","Missing",{"absent",0,0,"Guard","Empty"}} end
    if i%41==6 then spec={"LandGroupX","Empty",false} end
    local a=p0:CanConsiderFormingPlatoon(spec,prefix)
    local b=p0:CanFormPlatoon(spec,size)
    local c=p0:CanFormPlatoon(spec,size,center,radius)
    assert(p0:CanFormPlatoon(spec,size,center)==b)
    local group
    if i%3==0 then group=p0:FormPlatoon(spec,size)
    elseif i%3==1 then group=p0:FormPlatoon(spec,size,center,radius)
    else group=p0:FormPlatoon(spec,size,center) end
    result=flag(a)..flag(b)..flag(c).." "..group.plan
end
)lua";
struct Point { float x,y,z; };
struct Scene {
    U i;
    Point Position(U j) const {
        return {1.5f+float(int((j*7+i)%13)-6),float(j*37),-1.f+float(int((j*3+i)%9)-4)};
    }
    U Flags(U j) const { return i%13==0 ? 0:(i+j*3)%17; }
    U Type(U j) const { return (i+j)%4; }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Trial(Scene{i});
    return 0;
}
} // namespace platoonformationlua
