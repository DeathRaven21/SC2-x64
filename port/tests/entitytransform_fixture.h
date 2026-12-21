#pragma once
#include "freshproduction_fixture.h"

namespace entitytransform {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe,advance;
    float otherX,otherZ;
    bool Tank() const { return (order-123)%2; }
    explicit Trial(U i) : Plan(i,false,nullptr) {
        otherX=x+float(int(i%11)-5)*5.125f;
        otherZ=z+float(int(i%13)-6)*5.375f;
        if (otherX==x && otherZ==z) otherZ+=8;
        callbacks+=R"(
function unit:OnCreate()
    if actor then target=self else actor=self end
end
)";
        probe="local i="+std::to_string(i)+R"(
local e,u=entity_methods,actor
local a,b,c=(i%17-8)*.375,(i%21-10)*.513,(i%19-9)*.425
local function none(...) assert(select('#',...)==0) end
none(e.TranslateOrnament(u,ornament+.75,{a,b,c}))
none(e.RotateOrnament(u,tostring(ornament),{a,b,c,.55}))
none(e.TranslateOrnament(u,ornament,{1.25,'2.625',-1}))
none(e.RotateOrnament(u,ornament,{.5,-.5,.5,.5}))
none(e.RotateOrnament(u,2^63,{0,1,0,0}))
none(e.TranslateOrnament(u,-1,{1,2,3}))
none(e.TranslateOrnament(u,nil,{1,2,3}))
none(e.SetFractionComplete(u,(i%17-3)*.125))
local immediate=({false,true,0,'yes'})[1+i%4]
none(e.SetOrientationHPR(u,a,b,c,immediate))
local h=e.GetIncidentHeadingToEntity
assert(select('#',h(u,target))==1)
first,second,same=h(u,target),h(target,u),h(u,u)
assert(h(u,nil)==nil and h(nil,target)==target and h(u,{},'last')=='last')
)";
        advance="local i="+std::to_string(i)+R"(
local e=entity_methods
if i%5==0 then e.SetFractionComplete(actor)
elseif i%5==1 then e.SetFractionComplete(actor,'0.625')
else e.SetFractionComplete(actor,(i%11)*.125) end
if i%3==0 then e.SetOrientationHPR(actor)
elseif i%3==1 then e.SetOrientationHPR(actor,'.625',-2.25,false,true)
else e.SetOrientationHPR(actor,nil,'1.125',.5,false) end
)";
    }
};
} // namespace entitytransform
