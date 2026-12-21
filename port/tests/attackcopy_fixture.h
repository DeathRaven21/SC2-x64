#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace attackcopy {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Sample {
    U i;
    U Size() const { return (11*i+7)%23; }
    U Capacity() const { return i%6==0 ? Size()+10:(i/3)%18; }
    U Old() const { return (i>>1)%(Capacity()+1); }
    U Pick(U index) const { return ((i+index*59)^(i/9))%7; }
};
template<class Driver> int Cases(int n) {
    Driver d;
    for (U i=0;i<U(n);++i) {
        Sample sample{i};
        d.Entities(sample);
        d.List(sample,false);
        d.List(sample,true);
        std::putchar('\n');
    }
    d.Finish();
    return 0;
}
} // namespace attackcopy
