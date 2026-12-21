#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace beamcleanup {
using U=std::uint32_t;
inline void Check(bool v) { if (!v) std::abort(); }
struct Plan {
    U i;
    U Count() const { return (i*101)%37; }
    U Target(U j,U which) const { return ((i*7919u+j*17u)>>(which*4))%4; }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver test;
        Plan plan{i};
        std::printf("%u",i);
        test.Fill(plan);
        test.Trace();
        test.Drop(plan);
        test.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace beamcleanup
