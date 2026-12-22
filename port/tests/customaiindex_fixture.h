#pragma once
#include "customaiowners_fixture.h"

namespace customaiindex {
using namespace customaiowners;
inline std::string Name(U k) {
    if (k%4) return Item(k);
    std::string text="reload request "+std::to_string(k%23);
    if (k%8) text[0]=char(191+k%64);
    return text;
}
inline void Value(U id) { std::printf("=%x",id); }
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xc3c0e0};
    for (U i=0;i<trials;++i) {
        Probe p(i);
        std::printf("%u",i);
        for (U j=0;j<i%34;++j) {
            U id=random.Next()%13;
            U k=(i+j)%4?random.Next():j/4;
            U cmd=j%3?1:0;
            p.Set(k,Name(k),id,cmd,random.Next());
            p.Find(k,Name(k));
        }
        p.Find(0,Name(0));
        p.Find(0x80000000u,Name(random.Next()));
        p.Trace();
        p.Erase(random.Next(),random.Next());
        p.Trace();
        std::puts("");
    }
    Probe::Limits();
    return 0;
}
} // namespace customaiindex