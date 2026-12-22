#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace drawpoints {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline float Number(U u) { float x;std::memcpy(&x,&u,4);return x; }
template<class P> P Point(U v) {
    U a=0x7f800001u+(v&0x003ffffeu);
    return {Number(v&4?a:v),Number(v&8?a|0x80000000u:~v)};
}
template<class P> void Print(const P& p) { std::printf("%08x%08x",Bits(p.x),Bits(p.y)); }
template<class Driver> int Cases(int argc,char** argv) {
    using P=typename Driver::Point;
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U n=0;n<count;++n) {
        U state=0xaf94b672u+n;
        auto next=[&](){return state=1664525u*state+1013904223u;};
        P source[19]{};
        for (auto& p:source) p=Point<P>(next());
        Driver d;
        std::printf("%u ",n);
        for (U i=0;i<n%13;++i) d.Append(source[i]);
        d.Trace();
        for (U i=0;i<5;++i) {
            const U len=d.Size();
            for (U j=0;j<len;++j) d.At(j)=Point<P>(next());
            U pos=next()%(len+1),amount=next()%15;
            const P* start=source;
            if ((n+i)%3==0 && len) {
                U a=next()%len;
                start=&d.At(a);
                amount=next()%(len-a+1);
            }
            d.Insert(pos,start,start+amount);
            d.Trace();
        }
        d.Reset(n%3);
        d.Trace();
        for (U i=0;i<4;++i) d.Append(source[i]);
        d.Append(d.At(n%4));
        d.Trace();
        d.Reset((n+1)%3);
        d.Trace();
        d.Backward(source,n%14);
        for (auto& p:source) Print(p);
        std::puts("");
    }
    return 0;
}
} // namespace drawpoints
