#pragma once
#include "mauiframe_fixture.h"

namespace mauitest {
struct Command { U init,exit; const char* name; };
constexpr Command commands[]={
    {0x108a990,0x10bc430,"ShowStats"},
    {0x108a9d0,0x10bc460,"ShowArmyStats"},
    {0x108aad0,0x10bc520,"UI_DumpControls"},
    {0x108ab10,0x10bc550,"UI_DumpControlsUnderCursor"}
};
constexpr char statistics[]=R"(
local old=import
function import(path)
    if path=='/lua/system/debug/EngineStats.lua' or path=='/lua/system/debug/ArmyStats.lua' then
        emit('['..path..']')
        return {
            Toggle=function(...) emit(' toggle'..select('#',...)..':'..tostring((...))) end,
            Show=function(index,key,...)
                emit(' show'..type(index)..':'..tostring(index)..'/'..tostring(key)..'+'..select('#',...))
            end
        }
    end
    return old(path)
end
)";
struct Plan {
    U n;
    bool Session() const { return n%11!=2; }
    bool Primary() const { return n%5!=3; }
    bool Secondary() const { return n%7==1; }
    bool Army() const { return n%13!=7; }
    U Focus() const { return n%9==2?~0u:0; }
    U Id() const { return n%3==2?n*83177891u:n+7; }
    float X() const { return float(n%30); }
    float Y() const { return float(n%23+4); }
};
template<class Host> int Compare(int count) {
    for (U i=0;i<U(count);++i) {
        Host h;
        h.Run(frameSetup);
        h.Open(i);
        char code[64];
        std::snprintf(code,sizeof code,"build(%u)",i);
        h.Run(code);
        h.Run(statistics);
        h.Start({i});
        h.CommandText("ShowStats");
        h.CommandText("showstats networking ignored");
        h.CommandText("ShowArmyStats");
        h.CommandText("ShowArmyStats -18");
        h.CommandText("ShowArmyStats 16777217 construction extra");
        h.CommandText("ShowArmyStats 0000000000000000000004abc economy");
        h.CommandText("ShowArmyStats bad \"long key with spaces\"");
        dump=true;
        h.CommandText("UI_DumpControls");
        h.CommandText("ui_dumpcontrolsundercursor");
        dump=false;
        h.Stop();
        h.End();
        std::printf("%u %s\n",i,h.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
