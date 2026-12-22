#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace frameslots {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%x ",value); }
struct Pair { U a,b; };
struct Triple { U a,b,c; };

template<class Host> int Run(int argc,char** argv) {
    U cases=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<cases;++i) {
        U n=i%12,cap=n+(i/12)%6;
        Host host(n,cap);
        host.Trace();
        host.Insert(n/2,2,i);
        host.Insert(n+2,1,i+1);
        host.Trace();
        host.Assign((i*3)%15);
        host.Trace();
        host.Swap(i);
        host.Trace();
        host.Assign(0);
        host.Trace();
        host.Ranges(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace frameslots
