#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace attackdetach {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Driver> int Run(int count) {
    for (U i=0;i<U(count);++i) {
        Driver d(i%3);
        for (U j=0;j<6;++j) if ((i>>j)&1) d.Attach(j);
        auto dump=[&] {
            U mask=0;
            for (U j=0;j<6;++j) if (d.Linked(j)) mask|=1u<<j;
            std::printf("%02x ",mask);
        };
        dump();
        d.Destroy(i%3);
        dump();
        for (U j=0;j<6;++j) {
            d.Remove((j*5+i)%6);
            dump();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace attackdetach
