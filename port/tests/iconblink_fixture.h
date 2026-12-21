#pragma once
#include "float_fixture.h"
#include <cstdlib>

namespace iconblink {
using U=std::uint32_t;
using floats::Print;
struct Sample {
    U id,owner,start;
    bool unit;
    struct Beat { U focus; float health; } beat[10];
};

template<class Check> int Run(int argc,char** argv,Check check) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        const U owner=unsigned(i)%3;
        const U other=(owner+1)%3;
        const bool unit=(i&4)==0;
        const U id=((unit?0u:2u)<<28)|(owner<<20)|(i+1);
        const float full=float(100+(i*13)%1000);
        const float damaged=full-float(4+(i*7)%81);
        Sample s{id,owner,U(i*11+1),unit,
            {{owner,full},{owner,damaged},{owner,damaged},{owner,full},{other,damaged},
             {owner,damaged},{~0u,damaged-1},{owner,damaged-2},{other,full},{owner,0}}};
        if (i&1) s.beat[1].focus=~0u;
        if (i&2) s.beat[7].focus=other;
        check(s);
        std::puts("");
    }
    return 0;
}
} // namespace iconblink
