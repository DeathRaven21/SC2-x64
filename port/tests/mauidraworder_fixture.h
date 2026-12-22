#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr U controls=41;
inline U Parent(U i) { return (i-1)/4; }
inline U Next(U& n) { return n=n*1664525+1013904223; }
inline float Depth(U n) {
    if (!(n%23)) return Float(0x7fc10001);
    if (!(n%41)) return Float(0xff800000);
    return float(int(n%9)-4);
}
inline float Alpha(U n) {
    const float values[]{0,.0009f,.001f,-.001f,-.5f,1,Float(0x7fc10000),Float(0x7f800000)};
    return values[n%8];
}
inline U Count(U n) {
    constexpr U sizes[]{0,1,2,3,30,31,32,33,34,63,64,65,66,127,128,129,199,256,257,479,601};
    return sizes[n%21];
}
inline U Capacity(U n) {
    constexpr U caps[]{0,1,3,8,19,31,32,61,96,151,311,~0u};
    return caps[n/21%12];
}
inline void Item(U id) { std::printf(" %u",id); }
inline void Draw(U i,U pass) { std::printf(" d%u.%u",i,pass); }
inline void Pause(U i,bool b) { std::printf(" p%u.%d",i,b); }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    Driver d;
    U seed=774184u;
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        for (U i=0;i<controls;++i) {
            U x=Next(seed);
            d.Set(i,Depth(x>>6),Alpha(x>>11),(x>>17)&15,
                  (x%9)==0,i?(x%29)==0:n%23==5);
        }
        d.Build(n%4==0,(n%15)+1);
        d.Build(false,(n%6)+1);
        if (!(n%23)) d.PauseTree(n&1);
        d.Standalone(Count(n),Capacity(n),Next(seed));
        std::printf("\n");
    }
    return 0;
}
} // namespace mauitest
