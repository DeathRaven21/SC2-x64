#pragma once
#include "../entitybp.h"
#include "game_rules.h"

namespace unit32 {
inline void Register() {
    using U=std::uint32_t;
    entitytest::Register();
    rules32::RegisterRules();
    for (U fn:{0x10630a0,0x1067cf0,0x1067d10,0x1067e10,0x1067e30,
               0x10686d0,0x10686f0,0x1068710,0x1068730,0x1068750,0x1068780,
               0x10687c0,0x10687e0,0x1075ad0,0x106b8e0,0x106b900}) Call(fn);
    for (U fn:{0x1069960,0x1069980,0x10699c0,0x10699e0,0x1069a20,0x1069a40}) Call(fn);
    for (U fn=0x1069a80;fn<0x1069d80;fn+=32) Call(fn);
    Call(0x1069d80);
    Call(0x1069db0);
    for (U fn=0x1069df0;fn<0x1069ed0;fn+=32) Call(fn);
}
} // namespace unit32
