#pragma once
#include "mainmenu_fixture.h"

namespace optionskeyrows {
using mainmenu::U;
using mainmenu::Check;
inline void Entry(int pos,const char* key,const char* action) { std::printf(" %d(%s=%s)",pos,key,action); }
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Probe s(i);
        U seed=i;
        auto pick=[&](U n) { seed=seed*1664525u+1013904223u;return (seed>>8)%n; };
        for (U j=0;j<i%23;++j) {
            constexpr int order[]{0,1,-1,2147483647,-2147483647-1,79,0,-9};
            auto action=(j%5?"Action":"A long translated command ")+std::to_string(j);
            s.Add(order[pick(8)],j%3==0?"":j%3==1?"x":"Control + Shift + q",action,j);
        }
        s.Dump();
        auto pos=pick(s.Size()+1);
        s.Erase(pos,pos+pick(s.Size()-pos+1));
        s.Dump();
        if (i%3==1) s.Erase(0,s.Size());
        std::puts("");
    }
    return 0;
}
} // namespace optionskeyrows
