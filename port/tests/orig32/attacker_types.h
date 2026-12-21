#pragma once
#include "command_list.h"
#include "script_task.h"

namespace attacker32 {
using bvser32::U;
using bvser32::Word;
inline void RegisterTypes() {
    for (U f:{0x106f9d0,0x106f9f0,0x106fa30,0x106fa50,0x106fa90,0x106fd20,0x106fd40}) Call(f);
}
inline void ReleaseTypes() {
    for (U f:{0x10a7120,0x10a70f0,0x10a7090,0x10a7060,0x10a7050,0x10a7600,0x10a75a0}) Call(f);
}

struct Attacker {
    U data[0xb0/4]{};
    U Obj() { return P(data); }
    Attacker() { Call(0x6936c0,{},{Obj()}); }
    ~Attacker() { Call(0x693990,{},{Obj()}); }
};
} // namespace attacker32
