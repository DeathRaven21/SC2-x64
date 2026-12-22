#pragma once
#include "maui_host.h"

namespace mauitest {
constexpr U width[]{0,1,255,4096,0x01000001,0x7fffffff,0x80000001,0xffffffff};
constexpr U height[]{512,4095,31,0x01000003,0xfffffff1,0xffffff00,0x7ffffff0,1};
constexpr float X(U i) { return (int(i)-1)*3.25f; }
constexpr float Y(U i) { return (12-int(i))*2.5f; }
inline U Hash(U h,U n) { return (h^n)*16777619u; }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    U seed=0x3415;
    auto next=[&]() { return seed=seed*1664525+1013904223; };
    Driver d;
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        for (U i=0;i<16;++i) d.Add((i+n)%8);
        d.Trace();
        d.Erase(n%4,12+(n%4));
        d.Insert(n%5,(n+5)%8);
        d.Copy(n%6,n%5);
        d.Trace();
        d.Range((n/8)%7,n%8);
        d.Trace();
        for (U i=0;i<24;++i) {
            U op=(next()>>16)%6;
            U size=d.Size(),at=(next()>>12)%(size+1),id=(next()>>16)%8;
            if (op==0 && size) d.Copy(at,(next()>>12)%size);
            else if (op==1) d.Insert(at,id);
            else if (op==2) d.Range(at,id);
            else if (op==3) d.Erase(at,at+(next()>>12)%(size-at+1));
            else d.Add(id);
            if (i%6==5) d.Trace();
        }
        d.Finish();
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
