#pragma once
#include <cstdio>
#include <cstdlib>
namespace uienumrefs {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        U value=i<64?i:i*0xabc9ae3du;
        for (U j=0;j<7;++j) d.Test(j,value,(i%11)==j);
        std::puts("");
    }
    return 0;
}
} // namespace uienumrefs
