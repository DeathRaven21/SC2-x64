#pragma once
#include "customaioptions_fixture.h"
namespace labellines {
using namespace customaioptions;
inline U seed=0,number=0;
inline U Measure(const char* value) {
    constexpr U special[]={0,0x80000000u,0x403fffffu,0xc0100000u,0x7f800000u,0x7fc12345u,
                           0x4effffffu,0x4f000000u,0xff800000u,0x80000001u,0x3f800000u};
    U key=seed+number++;
    Text(value);
    if (seed%3==1) return floats::Bits(float(std::strlen(value)*7+key%4)*.875f);
    return seed%3?key*0x13948ff5u:special[key%11];
}
template<class T> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        seed=i;number=0;
        T p;
        U n=i%13;
        for (U j=0;j<n;++j) p.Add(Item(i+j*5));
        for (U at:{(i/17)%(n+2),n+1,0u}) {
            std::printf(" w%d",p.Width());
            p.Remove(at);
        }
        std::printf(" w%d",p.Width());
        p.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace labellines