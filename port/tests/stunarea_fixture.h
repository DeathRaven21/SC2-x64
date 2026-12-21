#pragma once
#include "freshproduction_fixture.h"

namespace stunarea {
using namespace freshproduction;
constexpr U slots=8;
struct Trial : Plan {
    std::string run;
    U seed;
    explicit Trial(U i) : Plan(i,false,nullptr),seed(31415+17*i) {
        count=2;mask=3;
        teamOptions+="setup1.Civilian=nil setup1.AIPersonality=nil setup1.Human=true\n";
        callbacks+=R"(
local serial=0
function unit:OnCreate()
    serial=serial+1
    self.id=serial
end
function unit:OnStunned(value)
    result=result..(value and 'S' or 's')..self.id
end
)";
        run="local i="+std::to_string(i)+" local p={"+std::to_string(x+10)+","+
            std::to_string(spawnHeight)+","+std::to_string(z)+"}\n"+R"(
local a={0,1,2,'ARMY_1','ARMY_2',nil,-1,999}
local army=a[1+math.mod(i,8)]
local arg={'33','0','100','-1','95.25','0.125','101'}
local chance=tonumber(arg[1+math.mod(math.floor(i/8),7)])
local radius=math.mod(i*13,33)+1
local friendly=math.mod(i,3)==0
local function apply(...)
    assert(select('#',StunArea(...))==0)
end
if math.mod(i,11)==0 then
    apply(army,p,radius)
else
    apply(army,p,radius,chance,math.mod(i,13)/4-0.5,friendly)
end
if math.mod(i,4)==1 then apply(army,p,65,nil,nil,true) end
)";
    }
};
} // namespace stunarea
