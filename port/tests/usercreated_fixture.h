#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace usercreated {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
struct Step {
    U at,id,source;
    bool alias;
    explicit Step(U size)
        :at((trial+size)%3 ? size : (trial*5+size*13)%(size+1)),
         id((trial+7*size)%8),source(size?(trial*7+size)%size:0),
         alias(size && (trial+size)%5==1) {}
};
inline void Sent(U listener,U id) { std::printf("%u%u",listener,id); }
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        Driver driver;
        std::printf("%u ",trial);
        driver.Reserve(trial%6);
        U count=trial%27;
        for (U i=0;i<count;++i) {
            if ((i+trial)%11==2) driver.Reserve(i+4);
            driver.Insert(Step(i));
            std::printf("%u.",driver.Capacity());
        }
        driver.Publish(count);
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace usercreated
