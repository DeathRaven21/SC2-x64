#pragma once
#include "unit_archive.h"
#include "sim_army.h"
#include "research_db.h"

namespace armyserde32 {
using namespace bvser32;

// The compact image needs the army-specific static registrations in
// addition to the shared simulation, unit, Lua and economy descriptors.
inline void Register() {
    unitarchive32::RegisterUnit();
    army32::RegisterConstants();
    for (U f:{0x106b060,0x106b080,0x106b180,0x1066f80,0x1066fa0,0x106b0c0,0x106b0e0,
              0x106ca90,0x106f340,0x106f360,0x106c0e0,0x106c100,0x106c140,0x106c160,
              0x106c1a0,0x106c1e0,0x106c200,0x106c220,0x106c260,0x106c280,
              0x107d990,0x107d9b0,0x107da50,0x107dab0,0x107dad0,0x107daf0,
              0x107dea0,0x107dec0,0x107df00,0x107df20,0x107df60,0x107df80,0x107dfc0,0x107dfe0,
              0x107e040,0x107e060,0x107e090,0x107e0d0,0x107e110,0x107e130,0x107e150,0x107e170,
              0x107e190,0x107e1b0,0x107e3e0,0x107e400,0x107e440,0x107e480,0x107e4a0,0x107e4e0,
              0x107e500,0x107e540,0x107e560,0x107e5a0,0x107e5c0,0x107e600,0x107e620,0x107e640,
              0x107e660,0x107e680}) Call(f);
    research32::RegisterTypes();
    for (U f:{0x10814e0,0x1081520,0x10815f0,0x1081610,0x1081640,0x1081680,
              0x10816c0,0x10816e0,0x1081700,0x1081740,0x1081a10,0x1081a30,0x1081a50,
              0x1081a80,0x1081ac0,0x1081b00,0x1081b20,0x1081bd0,0x1081c10,0x1081c50,
              0x1081c70,0x1081ca0,0x1081cc0,0x1081d00,0x1081d20}) Call(f);
    for (U f:{0x8106c0,0x8128d0}) {
        U p=Call(f);
        blueprint32::Check(p==0x18e2f84 && Word(p+12)==0x8106a0 && Word(p+16)==0x8106b0);
        Call(f==0x8106c0 ? 0x8106f0:0x810720);
        blueprint32::Check(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
    Call(0x107da70);
    Call(0xb661b0);
}

inline void Finish() {
    Call(0x10afb70);
    Call(0x10afb10);
    unitarchive32::FinishUnit();
}

struct Army {
    alignas(8) U words[0x320/4]{};
    U p=P(words);
    Army() { blueprint32::Check(Call(0x80bec0,{},{p})==p); }
    Army(const Army&)=delete;
    ~Army() { Call(0x816180,{},{p}); }
};
} // namespace armyserde32
