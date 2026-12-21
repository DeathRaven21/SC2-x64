#pragma once
#include "ai_brain_lua.h"

namespace brainlife32 {
using namespace aibrain32;
// For independent tests use Register(). Use Register(true) when the army
// fixture has already registered the builtins, category, and game rules.
inline void Register(bool afterArmy=false) {
    if (!afterArmy) aibrain32::Setup();
    else {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        taskcounts32::Prepare();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        for (U f:{0x1066240,0x10662a0,0x10662b0,0x106ca90,0x106cbd0,0x106ce60}) Call(f);
    }
    Check(Call(0x63ab30)==0x1577cec);
    Check(Call(0x675ee0)==0x1577cfc);
    Call(0x106eb60);
    Call(0x106ebc0);
    Check(Lookup(0x15438f0)==0x18d71f8 && Word(0x18d7200)==8);
    Check(Lookup(0x153fb6c)==0x18d7270 && Word(0x18d7278)==0x17c);
}
inline void Init(script32::State& vm) {
    blueprint32::Run(vm,R"(
        local t={'AverageJoe','None'}
        for j=3,33 do t[j]={0,1} end
        t[18]={} t[27]={}
        local b,p={},{}
        b.__index=b p.__index=p
        function import(k)
            if k=='/lua/ai/aipersonality.lua' then
                return {AIPersonality=p,AIPersonalityTemplate={t}}
            elseif k=='/lua/sim/aibrain.lua' then return {AIBrain=b} end
        end
    )");
}
inline U Construct(U brain,U army) {
    Check(Call(0x62b8a0,{0,army},{brain})==brain);
    return brain;
}
inline void ReleaseBrain(U brain) { Call(0x62bc00,{},{brain}); }
} // namespace brainlife32
