#include "orig32.h"
#include "../pathmath_fixture.h"

struct Pair2 { float x,y; };

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace pathmath;
    return Cases<Pair2>(argc>1?std::atoi(argv[1]):2048,[](auto p,auto b,float s) {
        auto v=p;
        Pair2 result;
        auto out=P(&result);
        if (Call(0xb925b0,{out,0,0,0,0,0,Bits(p.x)},{Bits(p.y)})!=out) std::abort();
        Pair(result);
        if (Call(0x671190,{0,P(&p)},{out})!=out) std::abort();
        Pair(result);
        if (Call(0x6711c0,{0,P(&v)},{P(&b)})!=P(&v)) std::abort();
        Pair(v);
        Call(0x6726a0,{0,P(&p),P(&b)},{out});
        Pair(result);
        Call(0x672600,{0,P(&p)},{out,Bits(s)});
        Pair(result);
        v=p;
        if (Call(0x6725d0,{0,P(&v)},{Bits(s)})!=P(&v)) std::abort();
        Pair(v);
        std::printf("%08x ",CallSSE(0x672540,{P(&b),P(&p)}));
        Call(0x6723d0,{0,P(&p),P(&b)},{out});
        Pair(result);
        Call(0x672460,{0,P(&b),P(&p)},{out});
        Pair(result);
        v=p;
        std::printf("%d ",Call(0x672370,{0,P(&v)},{Bits(s)})&255);
        Pair(v);
        v=p;
        std::printf("%d ",Call(0x672560,{P(&v)},{Bits(s)})&255);
        Pair(v);
    });
}
