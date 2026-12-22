#pragma once
#include "gsmpeers_fixture.h"
#include <cstring>

namespace gsmfinalize {
using gsmpeertest::U;
using gsmpeertest::Byte;
using gsmpeertest::Sent;
using gsmpeertest::Check;
inline U Bits(float value) {
    U word;
    std::memcpy(&word,&value,sizeof word);
    return word;
}
inline float Ping(U id) {
    std::printf(" ping%u",id);
    return float(id*7)+.375f;
}
struct Trial {
    U i;
    U Phase() const { return i%5==4?4:i%5==2?2:i%5==0?0:1; }
    bool Attached() const { return (i/3)%4!=2; }
    U Count() const { return (i/5)%4; }
    U Mode() const { return (i/7)%4; }
    bool Ready() const { return (i/6)%2; }
    bool Human(U n) const { return (i>>((n+1)%3))&1; }
    bool Final(U n) const { return (i>>(n+4))&1; }
    U Target() const { return 11+(i/3)%4; }
};
inline void Changed() { std::printf(" changed"); }
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        Driver d(t);
        d.CheckLock();
        for (U n=0;n<4;++n) std::printf(" %08x",d.Latency(11+n));
        d.Request();
        d.Cancel(t);
        d.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmfinalize
