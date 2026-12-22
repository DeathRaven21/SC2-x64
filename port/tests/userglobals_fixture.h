#pragma once
#include <cstdio>
#include <cstdlib>

namespace userglobals {
using U=unsigned;
inline constexpr U GroupCount=53;
template<class Host> int Run(int argc,char** argv) {
    Host host;
    host.Categories();
    U n=argc>1?U(std::atoi(argv[1])):256;
    U seed=0x1577f10;
    for (U i=0;i<n;++i) {
        for (U group=0;group<GroupCount;++group) {
            for (U j=0;j<5;++j) {
                seed=1664525u*seed+1013904223u;
                U value=i==0?(j==2?0x1000000u:0u):i==1?~0u:seed;
                std::printf(" %08x",host.Initialize(group,j,value));
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace userglobals
