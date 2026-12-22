#pragma once
#include "float_fixture.h"

namespace tabletest {
using U=unsigned;
struct Key { U a,b; };
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Trace {
    U hash=0x638e92d3;
    void Add(U v) { hash=(hash^v)*16777619u; }
    void Entry(U a,U b,U value) { Add(a); Add(b); Add(value); }
    void Print() { std::printf(" %08x",hash); }
};

template<class Driver> int Run(int argc,char** argv) {
    floats::Random rng{0x6372b0a1};
    U count=argc>1?std::atoi(argv[1]):256;
    for (U trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        Driver d;
        U n=trial%9==0 ? 300+trial%48:33+trial%69;
        Key keys[360]{};
        for (U i=0;i<n;++i) {
            Key key{rng.Next(),rng.Next()};
            if (i==0) key={0,0};
            if (i==1) key={~0u,0};
            if (i==2) key={0xdeadbeef,0x80000000u};
            if (i%7==6) key.a=keys[i-1].a;
            if (i%19==12) key=keys[i-5];
            keys[i]=key;
            d.Visit(key,i+1);
            if (i==0 || i==30 || i==36 || i==288) d.Dump();
        }
        d.Dump();
        for (U i=n;i;--i) d.Visit(keys[i-1],i+n);
        d.Dump();
        d.ResetEdges();
        d.Dump();
        for (U i=0;i<6;++i) d.Visit(keys[i],i+500);
        d.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace tabletest
