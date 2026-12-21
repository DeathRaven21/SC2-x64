#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace cmdunits {
using U=std::uint32_t;
constexpr U nUnits=12, nCommands=6, direct=nCommands-1;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U word) { std::printf(" %x",word); }

template<class State> int Run(U count) {
    State::Prepare();
    U seed=0x5d11d53bu;
    auto next=[&]() { return seed=seed*1664525u+1013904223u; };
    for (U i=0;i<count;++i) {
        State s;
        for (U j=0;j<nUnits;++j) {
            s.Configure(j,next(),next()%3,next()%5);
            s.Related(j,(i+3*j)%(nUnits+1));
        }
        s.Change(0,nUnits,true,false,0,0,true);
        s.Change(direct,nUnits,true,false,0,0,true);
        // Force duplicate insertion, invalid units and two inline spills.
        for (U j=0;j<nUnits;++j) {
            s.Change(0,j,true,false,0,0,true);
            s.Change(0,j,true,false,0,1,true);
            s.Change(direct,j,true,false,0,0,false);
            s.Change(direct,j,true,false,0,1,false);
            s.Change(1,j,true,false,1+(j%3),0,true);
        }
        // Rejections on attach must not suppress a later valid removal.
        for (U j=0;j<96;++j) {
            U cmd=(next()>>12)%nCommands, unit=(next()>>12)%nUnits;
            U action=next();
            s.Change(cmd,unit,action&1,action&2,(action>>2)%6<3 ? 0 : (action>>8)%4,
                     action>>12,action&16);
            if ((j+1)%32==0) s.Dump();
        }
        for (U j=0;j<nUnits;++j)
            for (U k=0;k<nCommands;++k) s.Change(k,j,false,false,3,0,false);
        s.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace cmdunits
