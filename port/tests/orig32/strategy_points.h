#pragma once
#include "blueprint_types.h"
#include "../strategypoints_fixture.h"

namespace strategy32 {
using namespace bvser32;
using simarmy::Require;

inline void RegisterPoints() {
    for (U f:{0x967870,0x968a40}) {
        auto p=Call(f);
        Require(p==0x18e9ee4 && Word(p+12)==0x967840 && Word(p+16)==0x967850);
        Call(f==0x967870?0x9678a0:0x9678d0);
        Require(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
    for (U f:{0x1085580,0x10855a0,0x10855e0,0x1085600,0x1085700,0x1085740,0xb661b0}) Call(f);
}
inline void FinishPoints() {
    for (U f:{0x10b8de0,0x10b8ea0,0x10b8ba0,0x10b8b40,0x10b8b10,0x10b8ab0}) Call(f);
}
} // namespace strategy32
