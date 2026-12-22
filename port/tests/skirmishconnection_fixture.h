#pragma once
#include "gsmfinalize_fixture.h"

namespace skirmishconnection {
using gsmfinalize::U;
using gsmfinalize::Bits;
using gsmfinalize::Check;
using gsmfinalize::Sent;
using gsmfinalize::Ping;
struct Trial {
    U i;
    U Count() const { return i%9; }
    U Start() const { return ((i*2654435769u)>>8)%10000+1; }
    U Key() const { return (i/9)%3; }
};
inline void Result(U time,U rate) { std::printf(" %x/%u",time,rate); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        T test(t);
        for (U n=0;n<t.Count()+1;++n) std::printf(" %x",test.Latency(t.Start()+n));
        test.Press(t.Key());
        test.Press(1);
        test.Press(0);
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishconnection
