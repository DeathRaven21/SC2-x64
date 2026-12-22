#pragma once
#include "float_fixture.h"
#include <string>

namespace scenariocon {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr auto init=R"(
result=''
local function act(...) result=result..'a'..select('#',...) return 1,2 end
local function fail() result=result..'e' error('synthetic failure') end
local named='Name with spaces'
local env=setmetatable({Act=act,Fail=fail,Off=false,[named]=act,
    LongNameOfScenarioCallback=act,
    Table=setmetatable({}, {__call=function() result=result..'t' end})},
    {__index=function() result=result..'i' return act end})
ScenarioInfo={Env=env}
)";
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1 ? std::atoi(argv[1]):512;
    constexpr const char* names[]={""," Act"," ACT"," Off"," Unknown"," \"Name with spaces\"",
        " Act 1 extra"," Off extra"," Table"," LongNameOfScenarioCallback"};
    for (U i=0;i<count;++i) {
        std::string command=i%3 ? "ScenarioMethod":"scenariomethod";
        command+=names[i%10];
        if (i%7==0) command+="; ScenarioMethod Act";
        bool cheats=i%4>=2;
        if (!cheats && i%3==1) command+="; sim_DebugCrash";
        d.Run(command.c_str(),cheats,i%9==0 ? 0xff:i%4);
    }
    return 0;
}
} // namespace scenariocon
