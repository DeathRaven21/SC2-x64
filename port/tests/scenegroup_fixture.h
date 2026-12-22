#pragma once
#include "uiscene_fixture.h"
#include "float_fixture.h"

namespace scenegroup {
using uiscene::Memory;
using uiscene::U;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline void Entry(U id,bool skip) { std::printf(" %u.%u",id,U(skip)); }
inline bool Skip(U i,U index) { return ((i+3*index)%7)==0; }
inline float Elapsed(U i) { return (int(i%199)-17)*.03125f; }

template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Memory io;
        io.data=uiscene::Generate(i);
        Probe probe(io);
        std::printf("%u",i);
        probe.Reverse(i,false);
        probe.Step(i);
        probe.Reverse(i,true);
        for (int j=0;j<5;++j) {
            int x=(int(i)+17*j)%700;
            int y=(int(i*17)+53*j)%540;
            std::printf(" @%u/%u",probe.Pick(x,y,false),probe.Pick(x,y,true));
        }
        std::puts("");
    }
    return 0;
}
} // namespace scenegroup
