#pragma once
#include "float_fixture.h"
#include <array>

namespace entitydb {
using U=std::uint32_t;
using floats::Print;
constexpr U count=48;
constexpr U types[]{0,1,2,3,4,5,8};
constexpr const char* names[]{"EntityCount","EntityCount_Unit","EntityCount_Projectile",
    "EntityCount_Prop","EntityCount_Blip","EntityCount_Shield","EntityCount_Other","EntityCount_Unknown"};
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"entitydb line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)

template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    floats::Random random{0x76cd60};
    T db;
    std::array<bool,count> live{};
    for (U turn=0;turn<n;++turn) {
        U slot=turn<count?turn:random.Next()%count;
        if (live[slot]) db.Release(slot);
        else {
            U type=types[turn%7];
            U prefix=(type<<28)|((turn%3)<<20);
            db.Allocate(slot,prefix);
        }
        live[slot]=!live[slot];
        if (turn%7==0) db.Tick(live,random.Next(),turn);
        if (turn%19==0) db.Ranges(turn%3);
        if (turn%37==0) db.Dirty();
        db.Stats();
        std::putchar('\n');
    }
    for (U slot=0;slot<count;++slot) if (live[slot]) db.Release(slot);
    db.Stats();db.Ranges(1);
    return 0;
}
} // namespace entitydb
