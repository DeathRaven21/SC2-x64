#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <string>

namespace rangereg {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"range registry %d\n",line);std::abort(); }
}
inline void Record(const std::string& name,U type) {
    std::printf("%zu.",name.size());
    for (unsigned char c:name) std::printf("%02x",unsigned(c));
    std::printf(".%u ",type);
}
template<class Registry> int Run(int argc,char** argv) {
    floats::Random random{0x9efa60};
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Registry::Inspect(i);
        Registry table;
        std::string keys[]{"","A","a","Sonar","Omni","Radar","AllIntel","AllMilitary",
                           "DirectFire","AntiNavy","A very long extractor name",
                           std::string("Radar\0suffix",12),std::string(3,char(0x90))};
        for (U j=0;j<32;++j) {
            const auto& key=keys[random.Next()%13];
            table.Insert(key,j&1);
            if (j%5==0) table.Dump();
        }
        while (table.Size()) {
            U begin=random.Next()%table.Size();
            U end=begin+1+random.Next()%(table.Size()-begin);
            table.Erase(begin,end);
            table.Dump();
        }
        std::puts("");
    }
    Registry::Limits();
    return 0;
}
} // namespace rangereg
