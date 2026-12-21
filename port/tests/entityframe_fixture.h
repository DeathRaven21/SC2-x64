#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace entityframe {
using U=std::uint32_t;
constexpr U invalid=0xf0000000u;
inline void Show(U n) { std::printf("%x ",n); }

struct Step {
    U flags,id,mode,count,value;
    Step(U i,U j) {
        flags=(i*0x9e3779b9u+j*0x3f4a234du)^(0x22338671u>>(j%16));
        id=0x100005u+(i&0xffu)*7;
        mode=1u<<((flags>>23)%3);
        count=(flags>>8)%7;
        value=(flags>>1)^0xad82f30au;
    }
    bool Flag(U n) const { return (flags>>n)&1; }
    U Child(U k) const { return Flag(k+12)?(0x400001u+((k+count)%6)):invalid; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver driver;
        for (U j=0;j<10;++j) {
            Step s(i,j);
            driver.Add(s,j==9);
        }
        // Print after all ten passes to observe snapshot ownership.
        driver.Output();
        std::putchar('\n');
    }
    return 0;
}
} // namespace entityframe
