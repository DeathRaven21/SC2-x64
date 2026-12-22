#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace uistate {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* commands[]={"probe","Probe_In","Probe_Target","pRobE_DetailedName","pRoD","report"};
constexpr const char script[]=R"(
result=''
function args(...)
    local s='('..select('#',...)
    for i=1,select('#',...) do
        local v=select(i,...)
        if type(v)=='table' then
            s=s..'['..table.concat(v,'|')..'/'..tostring(v.Shift)..'/'..tostring(v.Ctrl)..'/'..tostring(v.Alt)..']'
        else s=s..'/'..tostring(v) end
    end
    return s..')'
end
function import(path)
    result=result..'['..path..']'
    if fail then error('import') end
    return setmetatable({
        SetupUI=function(...) result=result..'setup'..args(...) end,
        StartSplashScreen=function(...) result=result..'splash'..args(...) end,
        StartHostLobbyUI=function(...) result=result..'host'..args(...) end,
        StartJoinLobbyUI=function(...) result=result..'join'..args(...) end,
        StartFrontEndUI=function(...) result=result..'front'..args(...) end,
        StartGameUI=function(...) result=result..'game'..args(...) end,
        ShowDesyncDialog=function(...) result=result..'desync'..args(...) end,
        NoteGameSpeedChanged=function(...) result=result..'speed'..args(...) end,
        NoteGameOver=function(...) result=result..'over'..args(...) end,
        IsInputLocked=function(...) result=result..'lock'..args(...) return locked end,
        OnApplicationResize=function(...) result=result..'resize'..args(...) end,
        OnBeat=function(...) result=result..'beat'..args(...) end,
        ActivateChat=function(...) result=result..'chat'..args(...) end
    },{__index=function() error('missing') end})
end
)";
struct Trial {
    U i;
    U Op() const { return i%8; }
    bool Reset() const { return i/8%3!=1; }
    int Index() const { return i%19?int(i%17)-5:0x7fffffff; }
    int Speed() const { return i%13?int(i%31)-15:-16777219; }
    std::vector<std::string> Names() const {
        std::vector<std::string> names;
        for (U k=0;k<i%5;++k) names.emplace_back(k%2?"short":"a considerably longer player name");
        return names;
    }
    std::string Begin() const {
        const char* lock[]={"true","false","nil","0","'text'"};
        const char* keys[]={"PROBE","pro","Probe_","Probe_i","probe_t","report","error","xx"};
        return "result=GetCurrentUIState()..':'..table.concat(ConTextMatches('"+std::string(keys[i/3%8])+
               "'),'|') locked="+lock[i/4%5];
    }
};
inline void Reset(bool game,int state) { std::printf(" reset(%d,%d)",game,state); }
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        d.Begin(t);
        bool ok=d.BeginUI(t);
        std::printf(" %d %d",ok,d.Current());
        d.Notify(t);
        bool beat=d.Beat();
        std::printf(" %d %d",beat,d.Locked());
        d.Trace();
    }
    return 0;
}
} // namespace uistate
