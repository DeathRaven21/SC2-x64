#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace cmdnav {
using U=std::uint32_t;
inline void Require(bool b) { if (!b) std::abort(); }
inline void Trace(U x) { std::printf(" %x",unsigned(x)); }
struct Data {
    unsigned ordinal,mask,movement,first,second,count,other;
    bool navigator,queue,attacker,skirmish,built,dead,destroyed,fly,linked,water;
    std::uint64_t flags;
    float level,x,z;
    const char* name;
    explicit Data(U round) {
        U seed=(round+1)*2654435761u;
        auto next=[&]() { return seed=seed*1664525u+1013904223u; };
        auto pick=[&](unsigned n) { return (next()>>6)%n; };
        ordinal=pick(160);
        mask=next();
        movement=pick(11);
        if (round%2) movement=(round&2)?3:5;
        first=pick(46);second=pick(46);
        count=pick(4);
        if (count>1) count=2;
        if (round%3==1) { first=2;second=4;count=2; }
        other=pick(3);
        navigator=pick(8)!=0;
        queue=pick(8)!=0;
        attacker=pick(2);
        skirmish=pick(2);
        built=pick(16)==0;
        dead=pick(16)==0;
        destroyed=pick(16)==0;
        fly=pick(2);
        linked=pick(4)==0;
        water=pick(4)!=0;
        flags=0;
        for (int n:{4,21,23,31,33,36}) if (!pick(n==4 ? 2:5)) flags|=std::uint64_t(1)<<n;
        x=pick(32)*.25f;
        z=pick(32)*.25f;
        level=round%3?float(pick(21)):x+2*z;
        name=round&1?"EXPERIMENTAL":"EXPERIMENTAL_CATEGORY";
    }
};
inline void Samples(std::uint16_t* data) {
    for (U z=0;z<=8;++z) for (U x=0;x<=8;++x) *data++=std::uint16_t(128*(x+2*z));
}
inline void LookupEvent(const char* name) {
    if (!std::strcmp(name,"EXPERIMENTAL")) Trace(0xc1);
    else { Require(!std::strcmp(name,"EXPERIMENTAL_CATEGORY")); Trace(0xc2); }
}
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):2048;
    Runner::Init();
    for (int i=0;i<n;++i) {
        Data d(i);
        Trace(i);
        for (int type=-1;type<=46;++type) {
            Trace(Runner::Capability(1u<<(i%32),type));
            Trace(Runner::Capability(d.mask,type));
        }
        Runner r(d);
        r.CheckAll(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace cmdnav
