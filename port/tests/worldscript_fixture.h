#pragma once
#include "worldselect_fixture.h"
#include <string>

namespace worldselect {
constexpr const char* names[]{"u0","u1","u2"};
constexpr const char* script=R"lua(
u0={id='A'} u1={id='B'} u2={id='C'}
result=''
local function trace(e)
    local u=''
    for i=1,table.getn(e.Units) do u=u..e.Units[i].id end
    result=result..'/'..u..'/'..e.CommandType..'/'..e.Target.Type..'/'..tostring(e.Clear)
end
function import(path)
    if path=='/lua/user/UserScriptCommand.lua' then
        return {VerifyScriptCommand=function(e)
            trace(e)
            local r={payload='world'}
            if mode==0 then return r end
            if mode==1 then return {AbilityId=false,UserValidated=false} end
            if ability then
                if mode==2 then r.AbilityId=0 else r.AbilityId='test' end
            else
                r.UserValidated=true
                if mode==2 then r.AuthorizedUnits={}
                elseif mode==3 then r.AuthorizedUnits={u2,u0}
                elseif mode==4 then r.AuthorizedUnits={u1,u1,u0}
                else r.AuthorizedUnits={u0} end
            end
            return r
        end}
    end
    if path=='/lua/ui/game/commandmode.lua' then
        return {OnCommandIssued=function(e)
            trace(e)
            local r=e.LuaParams
            result=result..'/'..r.payload..'/'..tostring(r.AuthorizedUnits)..'/'..tostring(r.AbilityId)
        end}
    end
    error(path)
end
)lua";
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"worldscript at %u\n",line);std::abort(); }
}
template<class Driver,class Rules> void ScriptOrders(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Plan p(i);
        for (auto& u:p.units) u.queued=true;
        Driver driver(grids,rules);
        driver.Apply(p);
        U action=i%2?0x2000000:0x4000000;
        Show(i);
        auto trace=driver.Test(action,(i/2)%6,i%7<3,i%5==0?1:0);
        std::printf("%s\n",trace.c_str());
    }
}
} // namespace worldselect
