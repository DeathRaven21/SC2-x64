#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace uiconsole {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* names[]={"UI_SetSkin","UI_RotateSkin","UI_RotateLayout","UI_Quit",
    "UI_HandleEscape","UI_ToggleGamePanels","UI_CreateHead1Map","UI_Lua"};
constexpr U index[]={13,14,15,16,17,18,21,25};
constexpr const char setup[]=R"(
trace=''
function spy(name)
    return function(...)
        trace=trace..' '..name..select('#',...)..':'..tostring((...))
        if fail then error('dialog') end
        return false
    end
end
function import(path)
    trace=trace..'['..path..']'
    return {
        SetCurrentSkin=spy('skin'),RotateSkin=spy('rotate'),RotateLayout=spy('layout'),
        HideGameUI=spy('hide'),CreateSecondView=spy('head'),ShowEscapeDialog=spy('quit'),
        GetCommandMode=function(...) trace=trace..' mode'..select('#',...) return mode,{} end,
        EndCommandMode=spy('end'),UpdateDisconnectDialog=spy('update')
    }
end
)";
inline void Message(const char* line) { std::printf(" {%s}",line); }
template<class Runner> int Run(int count) {
    Runner h;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        char mode[180];
        const char* modes[]={"'build'","''","nil","false","'silo'","42","'upgrade in progress'"};
        std::snprintf(mode,sizeof mode,"mode=%s fail=false",modes[i%7]);
        h.Begin(i%2==0,mode);
        const char* skin[]={"ui_setskin","UI_SetSkin UEF","ui_setskin \"team green\" next",
            "ui_setskin '1234567890123456789012345'","UI_SetSkin 12.75"};
        h.Visit(skin[i%5]);
        h.Visit(i%3?"ui_rotateskin - additional":"ui_rotateskin");
        h.Visit(i%4?"ui_rotatelayout":"UI_RotateLayout alternate");
        h.Visit("ui_quit");
        h.Visit("ui_handleescape");
        h.Visit("UI_ToggleGamePanels ignored");
        h.Visit("ui_createhead1map");
        const char* code[]={"ui_lua trace = trace .. ( 2 + 3 )","ui_lua trace='run' return 2,3",
            "UI_Lua","ui_lua broken +","ui_lua trace='q' error('caught')"};
        h.Visit(code[i%5]);
        h.Visit(nullptr);
        std::puts("");
    }
    return 0;
}
} // namespace uiconsole
