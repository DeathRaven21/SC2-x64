#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pathsearch {
using U=std::uint32_t;
using B=std::uint8_t;
struct Cell { std::int16_t x,z; };
static_assert(sizeof(Cell)==4);
constexpr U width=25,height=21;
inline U Pack(Cell p) { return std::uint16_t(p.x)|(U(std::uint16_t(p.z))<<16); }
inline Cell Point(int x,int z) { return {std::int16_t(x),std::int16_t(z)}; }
inline U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }
enum Test { Lower,Cardinal,Direction,Nearest,NearestRadius,Before,BeforeDir,
            First,FirstDir,Blocked,Adjust,Pair,Redirect,Outside,End };
struct Input {
    U seed;
    U Next() { seed=seed*1664525u+1013904223u; return seed>>8; }
    B cost[width*height];
    Cell origin,p,a,b,low,high,out;
    unsigned span,dir,skip,length;
    float distance;
    B limit;
    explicit Input(U i) : seed(0xa27534u+7919*i) {
        origin=i%3 ? Point(0,0):Point(int(Next()%21)-10,int(Next()%17)-8);
        for (auto& c:cost) {
            auto value=Next();
            switch (i%11) {
            case 0: c=255;break;
            case 1: c=0;break;
            case 2: c=B(253+value%3);break;
            case 3: c=B(17+value%5);break;
            default: c=B(value);break;
            }
        }
        p=Point(int(Next()%(width-2))+1+origin.x,int(Next()%(height-2))+1+origin.z);
        a=Point(int(Next()%32)-3+origin.x,int(Next()%27)-3+origin.z);
        b=Point(int(Next()%32)-3+origin.x,int(Next()%27)-3+origin.z);
        if (!(i%17)) a=b;
        if (!(i%23)) a=Point(-1,-1);
        if (!(i%31)) b=Point(-1,-1);
        low=Point(origin.x+1+Next()%7,origin.z+1+Next()%7);
        high=Point(origin.x+10+Next()%13,origin.z+10+Next()%11);
        out=Point(355,643);
        span=Next()%48;
        dir=i%16;
        skip=i%4 ? 0:Next()%15;
        if (skip) { a=Point(2,3); b=Point(22,18); }
        length=Next()%17;
        distance=(int(Next()%97)-32)*.5f;
        limit=i%11==3 ? 20:i%5==0 ? 254:i%5==1 ? 100:i%5==2 ? 0:B(Next());
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    for (U i=0,n=argc>1 ? U(std::atoi(argv[1])):4096;i<n;++i) {
        Input q(i);
        Driver d(q);
        std::printf("%u",i);
        d.DirectionLength(i);
        for (int op=Lower;op<End;++op) {
            auto out=op>=Adjust ? q.a:q.out,src=q.b;
            U status=d.Run(Test(op),out,src);
            std::printf(" %u:%x:%x",status,Pack(out),Pack(src));
        }
        std::puts("");
    }
    return 0;
}
} // namespace pathsearch
