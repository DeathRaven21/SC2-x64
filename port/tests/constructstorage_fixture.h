#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace production {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline U Priority(U seed,U index) {
    constexpr U values[]={0,~0u,17,42,0x80000000u,17,0x7fffffffu,4};
    return seed%7==0?2:values[(seed+index)%8];
}
inline void Print(U value) { std::printf(" %x",value); }
inline void Print(U id,U count,U cmd,U red) {
    std::printf(" %u:%x:%x:%u",id,count,cmd,red);
}
struct Row { U id,count,cmd,red; };

template<class T> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    U seed=0xbdcd70;
    auto random=[&] { seed=seed*1664525+1013904223;return seed; };
    for (int i=0;i<count;++i) {
        T model{U(i)};
        std::printf("%d",i);
        for (U j=0;j<65;++j) {
            Row row{random()%8,random(),random(),(random()>>18)&1};
            if (j && (random()>>17)%3) {
                U pos=j%5?random()%j:j;
                model.Insert(pos,random()%j);
            } else model.Push(row);
            Print(model.Capacity());
        }
        model.Dump();
        U size=33+random()%94;
        U ordinals[128]{};
        for (U j=0;j<128;++j) ordinals[j]=(random()>>11)%8;
        model.Sort(ordinals,size,U(i)%3);
        model.Builders(ordinals,random()%129,random()%129);
        std::puts("");
    }
    T::Limits();
    return 0;
}
} // namespace production
