#pragma once
#include "float_fixture.h"
#include <array>

namespace camqueues {
using U=unsigned;
using Shake=std::array<float,7>;
struct Follow { U launcher,projectile;float timeout; };
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Record,class Driver> void Run(floats::Random& random,U trial) {
    Driver queue(trial%9);
    for (U i=0;i<13;++i) {
        Record value{};
        if constexpr (sizeof(Record)==28) {
            for (auto& v:value) v=random.Finite();
        } else {
            value={random.Next(),random.Next(),random.Finite()};
        }
        U at=i?random.Next()%(i+1):0;
        if (trial%4==0) at=i;
        if (trial%4==1) at=0;
        U from=i && random.Next()%3==0?random.Next()%i:i;
        queue.Insert(at,from,value);
    }
    queue.Print();
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0x7817a0};
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Run<Shake,typename Driver::Shakes>(random,i);
        Run<Follow,typename Driver::Follows>(random,i);
        std::puts("");
    }
    Driver::Errors();
    return 0;
}
} // namespace camqueues
