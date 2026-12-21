#pragma once
#include "dispatchmap_fixture.h"
#include "float_fixture.h"
#include <cstring>
#include <string>
#include <vector>

namespace simcon {
using dispatchmap::Check;
using dispatchmap::U;
constexpr U count=69;
inline void Number(U n) { std::printf("%08x ",n); }
inline void Output(const char* text) { std::printf("[%s]",text); }
inline void Callback(U a,U b,U c,const std::vector<std::string>& args) {
    Number(a);Number(b);Number(c);
    for (auto& arg:args) Output(arg.c_str());
}

template<class Driver> int Cases(U n) {
    Driver::Init();
    {
        Driver a,b;
        a.Catalog();
        Driver::AddExtra();
        b.Trace();
        constexpr const char* script[]={
            "", "  ;  ;", "AI_RunOpponentAI", "ai_debugarmyindex -7",
            "sIM_TestVarBool true; sim_testvar += 7", "sim_TestVarBool show",
            "sim_TestVarBool tog", "sim_TestVarBool = 0", "sim_TestVarBool",
            "sim_TestVar = -41; sim_TestVar *= -3; sim_TestVar /= 2", "sim_TestVar",
            "sim_TestVarUByte = 255;sim_TestVarUByte += 5", "sim_TestVarUByte",
            "sim_TestVarFloat = -77.625;sim_TestVarFloat /= 3.5", "sim_TestVarFloat",
            "sim_TestVarStr \"alpha beta; gamma delta\"", "sim_TestVarStr",
            "sim_TestVarStr = \"\"", "MissingCommand abc; AI_DebugArmyIndex 54",
            "sim_TestVar 99; AI_DebugArmyIndex -11", "AI_DebugPathGraphs true",
            "AI_RenderDebugAttackVectors 0", "SIMCALL \"x y\";simcall z",
            "LocalBool on; LocalFloat 32; LocalInt += 100", "LocalFloat -= 9.125",
            "LocalInt -= 10; localbool tog", "LocalBool show",
            "ai_DebugArmyIndex += 1; SimCall a b c", "AI_DebugArmyIndex",
            "unknown; sim_TestVarUByte 7; unknown", "AI_RunOpponentAI off"
        };
        for (U i=0;i<n;++i) {
            auto& d=i%3?b:a;
            d.Run(script[i%(sizeof(script)/sizeof(script[0]))],i);
            d.Trace();
            std::puts("");
        }
        a.Catalog();b.Catalog();
        Driver::RemoveExtra();
    }
    Driver::Finish();
    return 0;
}
} // namespace simcon
