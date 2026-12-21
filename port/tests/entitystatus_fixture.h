#pragma once
#include "reclaimlua_fixture.h"

namespace entitystatus {
using namespace freshproduction;
struct Trial : reclaimlua::Trial {
    std::string prepare="local p=CreatePropResource(1,{96,0,96},'rock',10,15,20) assert(p==created)";
    bool tank,dead;
    unsigned flags;
    explicit Trial(U i) : reclaimlua::Trial(i),tank(i%2),dead(i%5!=1),flags(0x80000000u|(i&7)) {
        callbacks+=R"(
function unit:OnHealthChanged(a,b) result=result..'H'..a..','..b end
function unit:OnResurrected(source,cause,fraction)
    result=result..(source==self and 'S' or 'N')..cause..','..fraction
end
)";
        probe="local i="+std::to_string(i)+R"(
local e,u=entity_methods,actor
local function none(...) assert(select('#',...)==0) end
local function states()
    for _,name in ipairs({'None','DoNotTarget','IsUsable'}) do
        assert(select('#',e.IsEntityState(u,name))==1)
        result=result..(e.IsEntityState(u,name) and '1' or '0')
    end
end
states()
none(e.SetEntityState(u,'DoNotTarget',i%3==0))
none(e.SetEntityState(u,'ENTITYSTATE_IsUsable',({false,true,0,''})[1+i%4]))
none(e.SetEntityState(u,'not_an_entity_state',true))
none(e.SetEntityState(u,'none'))
states()
local who=nil
if i%3>0 then who=u end
if i%7==0 then none(e.Resurrect(u,who,'Recovered'))
elseif i%7==1 then none(e.Resurrect(u,who,75,'0.75'))
elseif i%7==2 then none(e.Resurrect(u,who,'A long resurrection reason',1.25))
else none(e.Resurrect(u,who,'Script',(i%21-2)*.0625)) end
states()
none(e.Resurrect(u,nil,'Repeat',.875))
none(e.SetEntityState(created,'IsUsable',i%3==1))
none(e.Resurrect(created,u,'Recovered',(i%9)*.1875))
result=result..(e.IsEntityState(created,'IsUsable') and 'U' or 'N')
)";
    }
};
} // namespace entitystatus
