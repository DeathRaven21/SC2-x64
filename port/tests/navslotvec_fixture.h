#pragma once
#include "float_fixture.h"

namespace navslotvec {
using U=std::uint32_t;
constexpr U limit=16;
inline void Out(U u) { std::printf("%x,",u); }
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Row {
    U owner,id,descriptor,f[10],flags,next,prev;
};
static_assert(sizeof(Row)==64);
struct Trial {
    U n,at,spare,alias;
    Row src[limit+1]{};
    explicit Trial(U i) : n(i%limit) {
        floats::Random random{0xb40e10u+i*7919u};
        at=i%7?random.Next()%(n+1):n;
        spare=i%3==0?0:1+random.Next()%5;
        alias=n && i%4?random.Next()%n:n;
        for (U j=0;j<=n;++j) {
            auto& p=src[j];
            p.owner=j+1;p.id=random.Next();p.descriptor=random.Next()&65535;
            p.flags=random.Next()&65535;
            for (auto& x:p.f) {
                x=random.Next();
                if (random.Next()%4==0) x=0x7f800001u|(x&0x803fffffu);
            }
            p.next=p.id^0x5599;p.prev=p.id^0xaa77;
        }
    }
};
inline void Show(const Row& v,bool high=false) {
    Out(v.owner);Out(v.id);Out(v.descriptor&65535);
    for (auto f:v.f) Out(f);
    Out(v.flags&(high?65535:0x7ff));
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Trial d(i);
        Driver t;
        t.Copy(d);t.Insert(d);
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace navslotvec
