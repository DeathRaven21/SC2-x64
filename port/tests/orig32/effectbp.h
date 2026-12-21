#pragma once
#include "blueprint_types.h"
#include "game_rules.h"

namespace fx32 {
using namespace bptest;
inline U types[3],base;
inline void Register() {
    blueprint32::Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    rules32::RegisterRules();
    for (U f:{0x10655e0,0x1065600,0x1067040,0x1067060,
              0x1068cf0,0x1068d10,0x1068d50,0x1068830,0x1068840,0x1068860,0x1068880,0x10688a0}) Call(f);
    base=Lookup(0x1536450);
    types[0]=Lookup(0x1536498);
    types[1]=Lookup(0x1536474);
    types[2]=Lookup(0x15364c0);
}
inline U Make(U type) {
    U ref[2]{};
    Call(Word(type+0x48),{},{P(ref)});
    Check(ref[0] && ref[1]==type);
    return ref[0];
}
inline void Drop(U type,U object) { Call(Word(type+0x50),{},{object}); }
inline void Shutdown() {
    for (U a:{0x109e840,0x109e7e0,0x109e780,0x109e720,0x109e700}) Call(a);
}
} // namespace fx32
