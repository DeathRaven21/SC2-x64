#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace queryslots {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Digest {
    U h=1;
    void Word(U n) { h=h*16777619u+n; }
    void Slot(int jumps,int step,U index) { Word(jumps);Word(step);Word(index); }
};

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        Digest out;
        U seed=i;
        auto draw=[&] { return (seed=seed*1664525u+1013904223u)>>8; };
        if (i&1) host.Reserve(32);
        U count=0;
        for (U j=0;j<12;++j) {
            U pos=j%4==0 ? count:draw()%(count+1);
            U copies=j%3==0 ? 1 : draw()%7;
            U from=count && j%2 ? draw()%count:count;
            host.Insert(pos,copies,from,i+13*j);
            count+=copies;
            host.Snapshot(out);
        }
        host.Copy(out,i%3);
        host.ResetHits(out,i%23);
        std::printf("%08x\n",out.h);
    }
    return 0;
}
} // namespace queryslots
