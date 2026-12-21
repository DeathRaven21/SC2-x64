#pragma once
#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"

namespace scripttask32 {
using namespace bvser32;
// The compact loader omits static initialization. Restore only the types
// and serializers needed for a reflected Lua task graph.
inline void Setup() {
    taskcounts32::Prepare();
    Redirect();
    for (U fn:{0xb5ec70,0xb5edb0,0x406610,0x4067d0,0x406860,0x406ca0,0x4079c0,0x407fc0,0x408320,
               0x4083b0,0x408860,0x408a30,0x409050,0x408bb0,0x40a1e0,
               0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,0x1065920,
               0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,0x1065e60,0x1065e90,
               0x1065ed0,0x1066240,0x1066260,0x10662a0,0x10662b0,0x10663a0,0x10663c0,0x1066400,
               0x1066420,0x1066460,0xb661b0}) Call(fn);
}
inline void Finish() {
    for (U fn:{0x109bed0,0x109bea0,0x109be40,0x109be10,0x109bdb0,
               0x109bc10,0x109bca0,0x109bc40,0x109bbb0}) Call(fn);
}

struct Stage {
    U data[5]{};
    Stage() { Call(0x408d00,{P(data)}); }
    ~Stage() { Call(0x408d40,{},{P(data)}); }
    Stage(const Stage&)=delete;
    void Tick() { Call(0x408ec0,{0,P(data)}); }
    void Destroy() { Call(0x408db0,{0,0,0,0,P(data)}); }
    U NewThread(U task) { return Call(0x408e30,{0,0,0,0,task,P(data)},{1}); }
    U Head(bool waiting) const { return P(data)+(waiting?8:0); }
};

inline void Attach(script32::State& state,U object,const char* name) {
    U table[5]{};
    Call(0x46f8c0,{},{state.Get(),P(name)});
    Call(0x46f450,{0,P(table)},{P(state.wrapper),U(-1)});
    Call(0x4fb3a0,{P(table),object});
    Call(0x41f710,{0,P(table)});
    Call(0x426690,{},{state.Get(),U(state.Top())});
}
} // namespace scripttask32
