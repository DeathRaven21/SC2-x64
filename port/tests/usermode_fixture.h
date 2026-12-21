#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace usermode {
using U=std::uint32_t;
inline void Verify(bool condition,unsigned line=__builtin_LINE()) {
    if (!condition) { std::fprintf(stderr,"usermode at %u\n",line);std::abort(); }
}

constexpr const char* records=R"lua(
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='longengineername',Categories={'SELECTABLE'}}
)lua";
constexpr const char* script=R"lua(
a={id='A'} b={id='B'} c={id='C'} d={id='D'}
payload={name='UI',elements={10,20}}
result=''
local function record(order)
    local t=order.Target
    local p=t.Position
    local u=''
    for i=1,table.getn(order.Units) do u=u..order.Units[i].id end
    local x=order.LuaParams
    local payload='none'
    if x then payload=x.name..x.elements[2] end
    local xyz=p and (p[1]..','..p[2]..','..p[3]) or '-'
    result=result..'/'..u..':'..order.CommandType..':'..order.Blueprint..':'..
        tostring(order.Clear)..':'..t.Type..':'..type(t.EntityId)..':'..
        tostring(t.EntityId)..':'..xyz..':'..payload
end
function import(path)
    if path=='/lua/ui/game/commandmode.lua' then
        return {
            EndCommandMode=function(v) result=result..'end='..tostring(v) end,
            OnCommandIssued=function(order) record(order) end,
        }
    elseif path=='/lua/user/UserScriptCommand.lua' then
        return {VerifyScriptCommand=function(order) record(order); return order.CommandType end}
    end
    error(path)
end
)lua";
inline U UnitId(U i) { return i==3 ? 0x83000016u:12+i; }
constexpr const char* names[]={"a","b","c","d"};
constexpr const char* other="payload={name='SIM',elements={30,40}}";
struct Plan {
    U type,target,entity,unitCount,blueprint,payload;
    bool clear;
    float position[3];
    explicit Plan(U i) : type(i%4==0?2:i%4==1?9:i%4==2?17:30),target(i%3),
        entity(i%5==0?45:i%7==5?UnitId(3):13),unitCount(i%6),blueprint((i/4)%3),payload((i/9)%3),clear(i%7<4),
        position{float(i%20),-4.5f,float(128-(i%25))} {}
};
template<class Driver,class Rules> void Run(Rules rules,unsigned n) {
    for (U i=0;i<n;++i) {
        Driver vm(rules);
        std::printf("%u %s\n",i,vm.Test(Plan(i)).c_str());
    }
}
} // namespace usermode
