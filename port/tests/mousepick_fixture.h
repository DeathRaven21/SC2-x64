#pragma once
#include "maui_host.h"

namespace mousepick {
using mauitest::U;
using mauitest::Check;
constexpr U count=3,perLayer=4;
struct Box {
    int x0,y0,x1,y1;
    bool visible,skip,secondary;
};
struct Sample {
    int message,x,y;
    unsigned flags;
    int wheel=0,delta=0;
    bool skipped=false;
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):2048;
    Host host;
    U state=0x9b70e0;
    auto next=[&](){ state=state*1664525u+1013904223u;return state>>8; };
    for (U i=0;i<n;++i) {
        int x=int(next()%73)-17,y=int(next()%61)-11;
        host.Count(i%7==1?0:count);
        for (U layer=0;layer<count;++layer) {
            host.SetLayer(layer,next()%7!=1,next()%7!=2);
            for (U j=0;j<perLayer;++j) {
                auto a=int(next()%51)-20,b=int(next()%41)-20;
                host.Set(layer*perLayer+j,{a,b,a+40,b+39,next()%7!=1,next()%9==3,bool(next()&1)});
                if (i%5==1) x=a;
                if (i%5==2) y=b+39;
            }
        }
        std::printf("%u %d %d ",i,host.Pick(x,y,false),host.Pick(x,y,true));
        host.Classify({int(i%13),x,y,next()%64});
        std::putchar('\n');
    }
    return 0;
}
} // namespace mousepick
