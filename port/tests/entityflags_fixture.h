#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace entityflags {
using U=std::uint32_t;
template<class Test> int Cases(int argc,char** argv) {
    Test test;
    int count=argc>1?std::atoi(argv[1]):2048;
    U seed=98;
    auto next=[&](){ return seed=1664525u*seed+1013904223u; };
    for (int i=0;i<count;++i) {
        U index=i%7==1?~0u:next()%190;
        U flags=next(),offset=i%7==1 ? (~0u>>5) : next()%4;
        U bits[]{next(),next(),next()};
        U n=offset==(~0u>>5)?1:next()%4;
        if (index==~0u) bits[0]=~0u;
        test.Set(i%3,index,i%8==0,flags,i&1,offset,bits,n);
        std::printf("%x %d %d %d",test.Index(),test.IsProp(),test.IsBuilding(),test.Ally(test.Index()));
        for (U b:{0u,1u,31u,32u,255u,flags,~0u}) std::printf(" %d",test.Flag(b));
        for (U b:{0u,31u,32u,90u,index,~0u}) std::printf(" %d",test.Ally(b));
        std::puts("");
    }
    return 0;
}
} // namespace entityflags
