#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <initializer_list>

namespace beamcleanup {
inline void PrintFloat(float f) {
    std::uint32_t v;
    std::memcpy(&v,&f,4);
    std::printf("%08x",v);
}
using U=std::uint32_t;
inline void Check(bool v) { if (!v) std::abort(); }
struct Plan {
    U i;
    U Count() const { return (i*101)%37; }
    U Target(U j,U which) const { return ((i*7919u+j*17u)>>(which*4))%4; }
    U Capacity() const { return Count()+(i%2?4:0); }
    float Sample(U j,U channel) const { return float(int((i*479+j*73+channel*19)%1999)-999)*.125f; }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver test;
        Plan plan{i};
        std::printf("%u",i);
        test.Fill(plan);
        test.Trace();
        if (plan.Count()) {
            U count=plan.Count();
            for (U pos:{count/2,0u,count+2}) {
                test.Insert(pos,(plan.i*17+pos)%count);
                ++count;
                test.Trace();
            }
        }
        test.Drop(plan);
        test.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace beamcleanup
