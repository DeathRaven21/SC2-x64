#pragma once
#include "customaiowners_fixture.h"

namespace customairelease {
using namespace customaiowners;
constexpr U count[]{7,6,4,4};
inline void Trace(unsigned order) { std::printf(".%u",order); }
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p;
        std::vector<U> first,second;
        for (U j=0;j<4;++j) {
            U k=(j+(i%4))%4;
            p.Add(k);
            ((i>>(2+k))&1?first:second).push_back(k);
        }
        if (i%3==1) std::reverse(first.begin(),first.end());
        if (i%3==2) std::reverse(second.begin(),second.end());
        p.TraceLayers();
        p.Release(first);
        p.TraceLayers();
        p.Release(second);
        p.TraceLayers();
        std::puts("");
    }
    return 0;
}
} // namespace customairelease