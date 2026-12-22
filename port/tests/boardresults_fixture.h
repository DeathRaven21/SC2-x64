#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace boardresults {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Name(U i) {
    return i%4?std::string(i*29%85,'a'+i%26):"";
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Probe p;
        auto count=i*11%37;
        p.Fill(i,count);
        auto first=count?i%count:0;
        p.Shrink(first);
        std::printf("%u %u",i,p.Count());
        for (U j=0;j<first;++j) std::printf(" [%s]",p.At(j));
        p.Release();
        Check(!p.Count());
        std::printf(" %u\n",p.Count());
    }
    Probe::Limits();
    return 0;
}
} // namespace boardresults