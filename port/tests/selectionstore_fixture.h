#pragma once
#include "float_fixture.h"
#include <cstdlib>

namespace store {
using U=unsigned;
constexpr U n=13;
inline void Check(bool p) { if (!p) std::abort(); }
inline void Put(U value) { std::printf(" %x",value); }
template<class Host>
int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x132774u};
    for (int i=0;i<count;++i) {
        Host test;
        for (U j=0;j<3;++j) {
            U limit=rng.Next()%(2*n);
            for (U k=0;k<limit;++k) {
                // Index n is a null pointer. Distinct objects reuse the same few IDs.
                U index=rng.Next()%(n+1);
                test.Add(index);
                if ((k%4)==1) test.Add(index);
            }
            test.Dump();
            U expired=rng.Next()%n;
            test.Add(expired);
            test.Expire(expired);
            test.Add(expired);
            test.Dump(expired);
            if (j<2) test.Clear(j==0);
        }
        test.Flashes(rng.Next()%8,rng.Next());
        std::puts("");
    }
    return 0;
}
} // namespace store
