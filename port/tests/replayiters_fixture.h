#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace replayiters {
using U=std::uint32_t;
inline void Check(bool pass,int line=__builtin_LINE()) {
    if (!pass) { std::fprintf(stderr,"replay iterators %d\n",line);std::abort(); }
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        U size=1+i%64,word=i*0xb1e752d5+0x498c20e7u;
        U left=word%size,right=i%3?(word>>10)%size:left;
        std::printf("%u",i);
        Probe{}.Test(size,left,right,word);
        std::puts("");
    }
    return 0;
}
} // namespace replayiters
