#pragma once
#include <cstdio>
#include <cstdlib>

namespace lightpool {
using U=unsigned;
template<class Pool> int Run(int n) {
    Pool pool;
    for (U i=0;i<U(n);++i) {
        std::printf("%u",i);
        for (U j=0;j<1+(i*37)%59;++j) std::printf(" %u",pool.Allocate());
        for (U j=0;j<32;++j) {
            U id=(i*51+17*j)%165;
            if (pool.Active(id)) pool.Release(id);
        }
        for (U j=0;j<10;++j) std::printf(" %u",pool.Allocate());
        if ((i%4)==3) pool.Clear();
        for (U j=0;j<160;j+=32) {
            U result=0;
            for (U k=0;k<32;++k) if (pool.Active(j+k)) result|=1u<<k;
            std::printf(" %08x",result);
        }
        std::puts("");
    }
    pool.Clear();
    return 0;
}
} // namespace lightpool
