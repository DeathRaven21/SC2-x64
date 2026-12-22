#pragma once
#include <cstdio>
#include <cstdlib>

namespace armyslots {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Driver> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):1024;
    Driver driver;
    for (U i=0;i<trials;++i) {
        U count=(i*37)%257;
        driver.Fill(count,i%3?0:1+i%4,i%3==2);
    }
    driver.Limit();
    return 0;
}
} // namespace armyslots
