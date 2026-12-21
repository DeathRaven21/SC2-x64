#pragma once

namespace freshproduction {
// Local UI module for the normal import, selection and command callbacks.
constexpr const char* factoryView=R"lua(
factory={}
local ended,issued=0,0
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return {
        EndCommandMode=function(clear)
            assert(clear==false and issued==0)
            ended=ended+1
        end,
        OnCommandIssued=function(order)
            assert(order.CommandType=='BuildFactory' and order.Blueprint==product)
            assert(order.Clear==true and order.Target.Type=='None')
            assert(order.Units[1]==factory and order.Units[2]==nil)
            issued=issued+1
        end,
    }
end
function build()
    local picked=SelectUnits{factory}
    assert(picked[1]==factory and GetSelectedUnits()[1]==factory)
    IssueBlueprintCommand('BuildFactory',product,1,true)
    assert(ended==1 and issued==1)
end
)lua";
} // namespace freshproduction
