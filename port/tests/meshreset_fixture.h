#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace reset {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"meshreset %u line %d\n",trial,line);
        std::abort();
    }
}
inline U Owners() { return 1+trial%4; }
inline U Levels(U owner) { return (trial+owner)%5; }
inline U Capacity(U owner,U level) { return 1+trial%17+owner*4+level; }
inline U Entries(U pass) { return 1+(pass*9+trial)%36; }
inline U Position(U i,U pass) { return i%3 ? (trial+pass*23)%(i+1) : i; }
inline bool Alias(U i) { return i>=2 && (i+trial)%4==1; }
inline void Entry(U id,U sort,U light,U secondary,bool animated) {
    std::printf(" %u/%u/%u/%u/%d",id,sort,light,secondary,animated);
}
inline void Span(U first,U last) { std::printf(" %u-%u",first,last); }
inline void Pass(U count,U entries,U capacity,U groups,U storage) {
    std::printf(" q%u/%u/%u/%u/%u",count,entries,capacity,groups,storage);
}

template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Driver d;
        for (U i=0;i<3;++i) d.Fill(i);
        d.Snapshot();
        d.ResetOne();
        d.Snapshot();
        d.Reload();
        d.Reset(0);
        d.Snapshot();
        d.Reload();
        d.Reset(1);
        d.Snapshot();
        d.Reload();
        d.Reset(2);
        d.Snapshot();
        d.Reload();
        d.Reset(0);
        d.Snapshot();
        d.Reattach();
        d.Reset(0);
        d.Snapshot();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace reset
