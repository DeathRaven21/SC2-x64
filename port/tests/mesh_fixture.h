#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace meshfixture {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* paths[]={"","missing","one","long/path/found/model-two.scm","three"};
inline U Lookup(const char* path) {
    for (U i=1;i<5;++i) if (!std::strcmp(path,paths[i])) {
        std::printf("/%u",i);
        return i==1?0:i-1;
    }
    std::abort();
}
inline U Name(U source,U i) {
    return ((source>>(3*i))&7)%5;
}
template<class D> int Cases(int argc,char** argv) {
    const U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):512;
    U seed=0x789450;
    auto next=[&] { return seed=seed*1664525+1013904223; };
    D::Setup();
    for (U t=0;t<count;++t) {
        D d;
        for (U i=0;i<8;++i) {
            auto source=next();
            auto mask=next();
            auto n=(mask>>5)%10;
            // Lookup failure, fallback success, an absent record, clear and
            // several successive multi-LOD replacements on a single entity.
            if (i==1) source=01111,n=4;
            if (i==4 || i==5) source=0342243132,n=9;
            bool fallback=i==1 || (mask&0x1000);
            if (i==0 || i==3 || i==7) d.Unlink();
            std::printf("[%u",i);
            d.Apply(i==2?"unregistered":i==6?"":"visual",source,n,fallback,mask);
            std::printf("]");
        }
        std::puts("");
    }
    return 0;
}
} // namespace meshfixture
