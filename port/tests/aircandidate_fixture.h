#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace candidate {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
inline U Bits(float v) { U x; std::memcpy(&x,&v,4); return x; }
inline float Value(U n,U i) {
    if (n%17==5 && !i) {
        U x=0x7f812345;
        float v;
        std::memcpy(&v,&x,4);
        return v;
    }
    return float(int(n%53)-20)*.5f+float(i)*2.75f;
}
inline U Count(U seed,U slot) { return (seed*3+slot*7)%13; }
inline U Id(U seed,U i) { return (seed+i)%13; }

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Driver d(i%12);
        Show(i);
        for (U step=0;step<11;++step) {
            U at=!step || (i+step)%3==0 ? step:(i+step*7)%step;
            d.Insert(at,i+step*13,step>2 && (step+i)%4==0);
            d.Report(step+1);
        }
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace candidate
