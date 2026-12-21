#pragma once
#include "bvser.h"

namespace unit32 {
using namespace bvser32;

// Run once per process. The caller prepares CRT redirects and executes
// 0xb661b0 after registering the other types used by the fixture.
inline void RegisterUnits(bool scriptBase=true,bool taskBase=true,bool transforms=true) {
    if (scriptBase) for (U f:{0xb5edb0,0x1066240}) Call(f);
    if (taskBase) for (U f:{0x407fc0,0x408320}) Call(f);
    if (transforms) for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x1067040,0x10670a0,0x1067310}) Call(f);
    for (U f:{0x5e4070,0x5e4740,0x1078160,0x1078230,0x1079f40,0x107a010}) Call(f);
}

// The tests use only initialized portions of the object. This sets up
// the original virtual tables and empty dirty list. It creates no Sim.
inline void SetupEntity(U p,bool unit=false) {
    Word(p)=unit ? 0x1375a6c:0x1371a24;
    Word(p+0x34)=unit ? 0x1375b24:0x1371adc;
    Word(p+0x60)=Word(p+0x64)=p+0x60;
}
struct alignas(8) Unit {
    U words[0x9b8/4]{};
    Unit() {
        words[0]=0x13759e4;
        SetupEntity(Entity(),true);
    }
    U Obj() const { return P(this); }
    U Entity() const { return Obj()+8; }
};
struct alignas(8) Entity {
    U words[0x2c8/4]{};
    Entity() { SetupEntity(P(this)); }
    U Obj() const { return P(this); }
};
} // namespace unit32
