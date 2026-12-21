#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace pnav {
using U=std::uint32_t;
constexpr int n=6;
inline void Require(bool condition) { if (!condition) std::abort(); }
struct Trial {
    std::uint8_t grid[64]{};
    int moves[n]{},x=0,z=0;
    U start=0,dead=0,attacks=0,navs=0;
    unsigned size=0;
    bool flying=false,agent=false,regions=false;
};
template<class Driver> int Cases(int trials) {
    U seed=0x83b0f0;
    auto next=[&] { seed=seed*1664525+1013904223;return seed>>8; };
    for (int trial=0;trial<trials;++trial) {
        Trial t;
        t.size=next()%(n+1);t.start=(next()%10)|((next()%9)<<16);
        t.x=int(next()%14)-2;t.z=int(next()%14)-2;
        if (trial%13==0) t.x+=65536;
        t.dead=next()&next();t.attacks=next();t.navs=next();
        t.flying=trial%7==0;t.agent=trial%11!=0;t.regions=trial%9!=0;
        for (auto& m:t.moves) m=int(next()%11);
        for (auto& c:t.grid) c=next()%7 ? next()%3:255;
        Driver d;
        d.Run(t);
        std::puts("");
    }
    return 0;
}
} // namespace pnav
