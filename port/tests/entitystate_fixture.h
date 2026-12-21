#pragma once
#include "freshproduction_fixture.h"

namespace entitystate {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe,warp;
    bool Tank() const { return (order-123)%2; }
    explicit Trial(U i):Plan(i,false,nullptr) {
        callbacks+=R"(
function unit:OnCreate() actor=self end
function unit:OnHealthChanged(a,b) result=result..'H'..a..','..b end
)";
        warp="local i="+std::to_string(i)+R"(
local p={32+i%25,.75+i%7,56+i%7}
if i%4==0 then assert(select('#',Warp(actor,p))==0)
elseif i%4==1 then assert(select('#',Warp(actor,p,nil,true))==0)
else assert(select('#',Warp(actor,p,{.5,-.5,.5,.5}))==0) end
)";
        probe="local i="+std::to_string(i)+R"(
local e,u=entity_methods,actor
local function check()
    local sx,sy,sz=e.GetScale(u)
    assert(e.GetMaxHealth(u)==u:GetMaxHealth() and e.GetHealth(u)==u:GetHealth())
    result=result..'/'..sx..','..sy..','..sz..':'..u:GetHealth()..','..u:GetMaxHealth()
end
check()
result=result..'/'..e.GetFractionComplete(u)
assert(e.SetScale(u,i%4+.25)==u)
e.SetMaxHealth(u,25+i%131)
e.SetHealth(u,nil,i%13*9.125-5)
check()
e.AdjustHealth(u,u,i%17*2.375-18.125)
if i%3==0 then assert(e.SetScale(u,'2.25',-1,0.875)==u)
elseif i%3==1 then e.SetScale(u,2,3) end
check()
local flags={'Never','Intel','Always'}
e.SetVizToFocusPlayer(u,flags[1+i%3])
e.SetVizToAllies(u,flags[1+(i+1)%3])
e.SetVizToEnemies(u,flags[1+(i+2)%3])
e.SetVizToNeutrals(u,flags[1+(i+2)%3])
local p={32+i%25,.25+i%6,56+i%7}
local q=({{0,1,0,0},{0,0,0,1},{.5,.5,-.5,.5},{0,.6,0,.8}})[1+i%4]
if i%5<2 then
    e.SetPosition(u,p,i%7<4)
    e.SetOrientation(u,q,i%9<5)
else
    e.SetOrientation(u,q,i%7<4)
    e.SetPosition(u,p,i%9<5)
end
)";
    }
};
} // namespace entitystate
