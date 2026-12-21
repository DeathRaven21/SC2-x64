#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace flight {
using U=std::uint32_t;
inline U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
inline void Show(U value) { std::printf("%x,",value); }
inline void Check(bool value) { if (!value) std::abort(); }
struct Point { float x,y,z; };
struct Attitude { float w,x,y,z; };

struct Trial {
    U seed,i;
    U Next() { return (seed=seed*1664525u+1013904223u)>>8; }
    float Random(float range) { return float(int(Next()%2001)-1000)*range/1000; }
    Point Vector(float range) { return {Random(range),Random(range),Random(range)}; }
    explicit Trial(U index) : seed(0x12577931u+index*17291),i(index) {}
    bool loaded=i&1,busy=i&2,hasTransport=(i%5)!=0,chaser=(i%7)==0,forward=i&8;
    U approach=i%3;
    float top=i%4==0?0:Random(72.f);
    float height=1.5f+float(Next()%27);
    float offset=Random(4),surface=Random(12),altitude=Random(26);
    float requested=i%4==0?0:Random(25);
    float landing=i%11<4?Random(26):std::numeric_limits<float>::infinity();
    float hover=i%6<3?0:Random(6);
    float move=i%9==1?1:Random(60),damping=Random(8);
    float lift=Random(6),limit=Random(10),scale=i%13?Random(1.4f):.5f;
    float elevation=1+float(Next()%32)*.5f,bank=Random(2);
    Point gravity=Vector(8),velocity=Vector(17),prior=Vector(20),direction=Vector(1);
    Attitude rotation{Random(1),Random(1),Random(1),Random(1)};
    bool guard=i&32,attack=i&64,descending=i&128,agent=i%3!=0;
    U mode=i%8;
    float start=1.f+float(Next()%22),turn=.1f+float(Next()%64)*.05f;
    float combat=.25f+float(Next()%40)*.125f,tight=Random(4),gain=Random(3);
    Point difference=Vector(35),arrival=Vector(1),facing=Vector(1),delta=Vector(.25f);
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    Driver d;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        Trial t(i);
        if (i%17==0) t.velocity={};
        if (i%19==0) t.rotation={1,0,0,0};
        if (i%23==0) { t.facing={0,0,1};t.direction={0,0,-1};t.delta={}; }
        if (i%29==0) { t.arrival={};t.difference={};t.direction={};t.facing={}; }
        if (i%31==0) { t.direction=t.facing;t.delta={}; }
        if (i%37==0) { t.facing={-.001f,0,-1};t.direction={.001f,0,-1};t.delta={}; }
        if (i%41==0) { t.start=0;t.difference={};t.top=0; }
        d.Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace flight
