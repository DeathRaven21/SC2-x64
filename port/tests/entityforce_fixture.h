#pragma once
#include "float_fixture.h"
#include <string>

namespace entityforce {
using U=std::uint32_t;
using floats::Bits;
constexpr U Count=7;
constexpr float x[Count]={40,40.5f,39.75f,39,42,37.5f,43.125f};
constexpr float z[Count]={40,40,40.25f,39,41,42,42.5f};
constexpr U masks[Count]={1,1,2,4,8,16,0x80000000u};
constexpr U members[3][2]={{1,2},{4,8},{0x80000010u,0}};
struct Case {
    U index;
    float mass,offset[3],position[3],rotation[4],motion[6];
    explicit Case(U i) : index(i) {
        floats::Random r{0x77b9b0+i};
        mass=i%17 ? .375f*float(i%9+1):0;
        for (float& f:offset) f=r.Value()*.01f;
        for (float& f:position) f=r.Value();
        for (float& f:rotation) f=r.Value()*.001f;
        for (float& f:motion) f=r.Value()*.01f;
    }
};
constexpr const char* init=R"lua(
brain,other={},{}
local mt={__index=moho.entity_methods}
actor,blip=setmetatable({},mt),setmetatable({},mt)
local function none(...) assert(select('#',...)==0) end
function step(i,t)
    local a,b,c=(i%31-15)*.325,(i%17-8)*.75,(i%49-12)*.117
    if t>2 then
        local fn=t==3 and AddAgentFalloffForce or AddAgentConstantForce
        local r=(i%7)*.75+.125
        local mode=i%10
        if mode==0 then none(fn())
        elseif mode==1 then none(fn(40,40))
        elseif mode==2 then none(fn(40,40,nil,nil))
        elseif mode==3 then none(fn(40,40,r,nil))
        elseif mode==4 then none(fn(40,40,r))
        elseif mode==5 then none(fn('40.5','39.75',r,'-3.5','Ally'))
        elseif mode==6 then none(fn(nil,nil,80,a))
        elseif mode==7 then none(fn(39.25,40.625,-r,c))
        elseif mode==8 then none(fn(40.5,40,.5,b))
        else none(fn(40+a,40+c,r,b)) end
        return
    end
    local e=t==1 and actor or blip
    if t==1 then
        none(e:AddLocalImpulse(a,b,c,.625,-3,2))
        none(blip:AddWorldImpulse(b,-c,a,4.25,-3,1))
    else
        none(e:AddLocalImpulse(a,'1.125',b,nil,4))
        none(actor:AddWorldImpulse(-b,a,'2.25',2,3,c))
    end
    local f=t==1 and e.AddAgentFalloffForce or e.AddAgentConstantForce
    local r=(i%12)*.5+.125
    local mode=i%10
    if mode==0 then none(f(e,nil,nil))
    elseif mode==1 then none(f(e))
    elseif mode==2 then none(f(e,r))
    elseif mode==3 then none(f(e,'1.25',nil,'Ally'))
    elseif mode==4 then none(f(e,r,.75,'Enemy'))
    elseif mode==5 then none(f(e,r,c,'Neutral'))
    elseif mode==6 then none(f(e,r,a,'Enemy',false))
    elseif mode==7 then none(f(e,r,b,'ALLIANCE_Ally'))
    elseif mode==8 then none(f(e,r,'1.75'))
    else none(f(e,r,c)) end
end
)lua";
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        d.Prepare(Case(i));
        for (U t:{1,2,3,4}) d.Step("step("+std::to_string(i)+","+std::to_string(t)+")");
        std::putchar('\n');
    }
    return 0;
}
} // namespace entityforce
