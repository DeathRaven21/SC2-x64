#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace drivercon {
inline constexpr const char* names[]{"SIM_interlocked","sim_issuethreaddebuglevel",
                                      "Net_Lag","sim_debugDELAY"};
template<class Driver> int Cases(int n) {
    const char* args[]{""," 0"," 1"," -3"," 0.125"," 99"," += 11"," *= 2"," /= 2"," 500"};
    for (int i=0;i<n;++i) {
        Driver d;
        for (int j=0;j<4;++j) {
            d.Describe(j);
            for (int k=0;k<10;++k) {
                auto command=std::string(names[j])+args[(i+j+k)%10];
                d.Run(command.c_str());
                d.Trace();
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace drivercon
