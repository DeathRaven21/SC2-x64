#pragma once
#include "float_fixture.h"
#include <array>

namespace scenefx {
using U=unsigned;
using floats::Bits;
inline U trial=0;
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"scenefx %u\n",trial); std::abort(); }
}
struct Sample {
    U head,token,width,height;
    int tick;
    float origin[2],size[2],fraction;
    bool enabled,list,complete;
};
inline void View(U x,U y,U w,U h,U a,U b) {
    std::printf(" V%u,%u,%u,%u,%x,%x",x,y,w,h,a,b);
}
inline void Copy(U color,U copy) { std::printf(" C%u,%u",color,copy); }
inline void DrawCall(bool wet,int tick,U fraction,U target=0) {
    std::printf(" D%u,%d,%x,%u",unsigned(wet),tick,fraction,target);
}
template<class F> int Run(int argc,char** argv,F test) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xa01800};
    for (trial=0;trial<n;++trial) {
        Sample s{};
        s.tick=int(random.Next());
        s.enabled=trial%4!=2;
        s.list=(trial&1)!=0;
        s.complete=(trial&2)!=0;
        s.head=(trial>>2)&1;
        s.token=100+s.head;
        s.width=800+trial;s.height=720+(trial%19);
        for (int i=0;i<2;++i) {
            s.origin[i]=float(int(random.Next()%1024)-88)/4;
            s.size[i]=float(random.Next()%3800+1)/2;
        }
        s.fraction=(random.Next()%1025)/1024.f;
        std::printf("%u",trial);
        test(s);
        std::puts("");
    }
    return 0;
}
} // namespace scenefx
