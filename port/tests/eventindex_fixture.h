#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <climits>
#include <string>

namespace eventindex {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"eventindex line %d\n",line); std::abort(); }
}
inline void Show(U x) { std::printf("%x ",x); }
inline int Key(U i) {
    if (i%17==0) return INT_MIN;
    if (i%17==1) return INT_MAX;
    return int(i%31)-15;
}
inline std::string Name(U i) {
    U k=i%31;
    auto name=std::string(k%3 ? 6:21,char('A'+k%26))+std::to_string(k);
    if (k%5==1) name[3]=0;
    return name;
}
inline void Flag(const char* key,U size,bool value) {
    for (U i=0;i<size;++i) std::printf("%02x",unsigned(key[i]));
    std::printf("=%d ",value);
}
inline U Link(U i,U j) { return (i+3*j)%8; }
template<class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver d;
        Show(i);
        U seed=i+91;
        auto draw=[&] { seed=1664525u*seed+1013904223u;return seed>>9; };
        for (U j=0;j<24;++j) {
            U k=draw();
            d.Add(k,j%3==0?0:j%3==1?~0u:draw());
            if (j%5==3) d.Erase(draw()%d.Size());
        }
        d.Trace();
        while (d.Size()) d.Erase(draw()%d.Size());
        d.Trace();
        std::putchar('\n');
    }
    Driver::Cleanup();
    return 0;
}
} // namespace eventindex
