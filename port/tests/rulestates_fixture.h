#pragma once
#include "float_fixture.h"
#include <string>

namespace rulestates {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline std::string Input(U key,U serial) {
    return "input={Description='revision"+std::to_string(serial)+"',Source='sample"+
           std::to_string(key)+"',Extra=true}";
}
template<class Driver> int Run(int n) {
    floats::Random rng{0x5b4d60};
    for (int i=0;i<n;++i) {
        Driver d;
        for (unsigned j=0;j<8;++j) {
            d.Attach(j);
            d.Trace();
            for (unsigned k=0;k<4;++k) {
                U key=rng.Next()%32;
                d.Apply(key,4*j+k);
                d.Apply(key,4*j+k+1);
                d.CheckLatest(key,4*j+k+1);
            }
        }
        d.Trace();
        d.Helpers();
        // A repeated attach registers another copy of the same root. Only
        // the first matching element is removed by a single detach.
        d.Attach(3);
        d.Trace();
        d.Detach(3);
        for (U j:{1u,5u,3u,0u,7u,6u,2u,4u}) {
            d.Trace();
            d.Detach(j);
            d.Apply(7,j);
        }
        d.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace rulestates
