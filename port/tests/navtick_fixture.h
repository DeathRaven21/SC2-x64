#pragma once
#include "path_search.h"
#include <initializer_list>

namespace navtick {
using namespace pathsearch;
constexpr U count=12,side=48;
inline void Out(U w) { std::printf("%x,",w); }
inline void Put(float v) { Out(Bits(v)); }
struct Frame {
    U seed,phase,subject,plane;
    float dt,amount[2],target[2];
    U Next() { seed=seed*1664525+1013904223;return seed>>8; }
    explicit Frame(U i) : seed(0xb42330+i*10007),phase(i%64) {
        subject=Next()%count;plane=Next()%3;
        float d[]{.1f,.05f,.125f,0.f};
        dt=d[i%11 ? 0:Next()%4];
        for (auto& v:amount) v=(int(Next()%257)-128)*(i%27?.03125f:1.5f);
        for (auto& v:target) v=float(Next()%17)+16;
    }
};
struct Data {
    float x,z,dir[2],goal[2],radius,padding,damping;
    U plane,mask,flags,mode,priority;
    explicit Data(Frame& f) {
        auto v=[&]() { return (int(f.Next()%33)-16)*.125f; };
        x=24.f+v();z=24.f+v();dir[0]=v();dir[1]=v();
        goal[0]=24+v()*4;goal[1]=24+v()*4;
        radius=float(1+f.Next()%7)*.25f;
        padding=float(f.Next()%5)*.5f;
        damping=f.Next()%6 ? float(f.Next()%7)*.125f : 1.f;
        plane=f.Next()%2;mask=f.Next()%4+1;
        flags=f.Next();mode=f.Next()%4;priority=f.Next()%3;
    }
};
struct Board {
    B bytes[side*side]{};
    void Clear(Frame& f) {
        for (auto& b:bytes) b=f.Next()%13?0:254+f.Next()%2;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    Driver d;
    for (U i=0;i<n;++i) {
        Frame f(i);
        std::printf("%u ",i);
        if (!f.phase) {
            d.Clear(f);
            for (U j=0;j<count;++j) d.Add(j,Data(f));
            d.Group(i>=4096);
        }
        d.Step(f);
        for (U j=0;j<count;++j) d.Report(j);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navtick
