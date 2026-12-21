#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace motiontest {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
inline U Bits(float f) { U x;std::memcpy(&x,&f,4);return x; }
inline void TraceEvent(const char* next,const char* old) { std::printf(" %s/%s",next,old); }
struct Rect { int x0,y0,x1,y1; };
struct Point { float x,y,z; };
inline void TracePoint(Point v) { Show(Bits(v.x)); Show(Bits(v.y)); Show(Bits(v.z)); }
constexpr int width=37,height=9;
struct Data {
    int layer,to,motion;
    bool withAgent,reply;
    U previous,now,bits;
    float cooldown;
    Point point;
    Rect a,b;
    explicit Data(U trial) {
        U seed=trial*2654435761u;
        auto next=[&]() { return seed=seed*1664525u+1013904223u; };
        auto pick=[&](U n) { return (next()>>8)%n; };
        int layers[]{0,1,2,4,8,16,3};
        layer=layers[trial%7];
        to=layers[trial/7%7];
        motion=trial/49%5;
        withAgent=pick(9)!=0;
        reply=trial&1;
        previous=pick(300);
        now=pick(300);
        bits=next();
        float times[]{0,-.5f,.2f,.29f,4.1f,33.4f,1.2e9f,1e30f,
                      std::numeric_limits<float>::quiet_NaN()};
        cooldown=times[trial%9];
        switch (trial%11) {
        case 0: previous=0;break;
        case 1: previous=~1u;now=1;break;
        case 2: previous=3;now=5;break;
        case 3: previous=0x80000000;now=~0u;break;
        }
        auto coord=[&] { return float(int(pick(401))-200)*.125f; };
        point={coord(),coord(),coord()};
        switch (trial%19) {
        case 0: point={0,0,0};break;
        case 1: point={0,2,1};break;
        case 2: point={0,-2,-1};break;
        case 3: point={.1e-8f,0,.1e-8f};break;
        case 4: point={3,4,0};break;
        }
        auto rect=[&] {
            int x=int(pick(44))-3,y=int(pick(14))-2;
            return Rect{x,y,x+int(pick(8)),y+int(pick(7))};
        };
        a=rect();b=rect();
        if (trial%5==0) a={0,0,4,4};
        if (trial%7==0) b={29,3,36,6};
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Data d(i);
        Runner r(d);
        Show(i);
        r.Heading(d.point);
        r.Heading(d.point);
        r.Heading({});
        r.Layer(d.to);
        r.Layer(d.to);
        r.Teleport(d);
        r.Reserve(d.a,true);
        r.Reserve(d.b,false);
        r.Release();
        r.Release();
        std::putchar('\n');
    }
    return 0;
}
} // namespace motiontest
