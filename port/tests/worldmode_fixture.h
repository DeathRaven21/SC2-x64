#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace worldmode {
using U=std::uint32_t;
constexpr const char* setup=R"lua(
local serial=0
local command={}
function command.GetCommandMode()
    local cases={'order','build','buildanchored','ping','','a much longer command name',false,serial}
    local name=cases[1+serial%9]
    local args={name='RULEUCC_Move',id=serial}
    active=args
    result='get/'..serial
    local arg=({args,124,true,'not a table'})[1+math.floor(serial/9)%5]
    serial=serial+1
    return name,arg
end
function command.StartCommandMode(name,data)
    result=result..'/'..type(name)..'/'..tostring(name)..'/'..type(data)
    if data then
        assert(data==active)
        data.calls=(data.calls or 0)+1
        result=result..'/'..data.name..'/'..data.id..'/'..data.calls
    end
end
local cursor={StopCursorText=function(...) result=result..'/stop'..select('#',...) end}
function import(path)
    if path=='/lua/ui/game/commandmode.lua' then return command end
    if path=='/lua/ui/uimain.lua' then return cursor end
    error(path)
end
)lua";
} // namespace worldmode
