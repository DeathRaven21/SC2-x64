#pragma once
#include "gsmpending_fixture.h"

namespace gsmjoin {
using gsmpending::U;
using gsmpending::Byte;
using gsmpending::Check;
using gsmpending::Sent;
using gsmpending::timestamp;
struct Trial {
    U i;
    U Case() const { return i%16; }
    U Mode() const { return (i/16)%4; }
    U Count() const { return 1+(i/64)%4; }
    U Existing(U n) const { return n?20*n:0; }
    U Limit() const { return Case()==7?Count():8; }
    U Candidate() const {
        if (Case()==3) return Existing(1);
        if (Case()==9 || Case()==11) return ~0u;
        return 10+20*((i/7)%4);
    }
    bool CheckFirst() const { return (i/5)&1; }
    bool CheckSecond() const { return (i/7)&1; }
    U Id() const { return 2000+i; }
    std::string Name() const { return "joining-player-"+std::to_string(i); }
};
inline U Address(U n) { return 0xc0000201u+n; }
inline unsigned short Port(U n) { return static_cast<unsigned short>(63000+n); }
inline unsigned long long PlatformId(U n) { return 0x3141592600000000ull+n; }
inline bool Gate(U id,U& reason,bool allow) {
    std::printf(" gate%u",id);
    if (!allow) reason=0x402;
    return allow;
}
inline void Player(U id,U team,U slot,U start) {
    std::printf(" player%u.%u.%u.%u",id,team,slot,start);
}
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Trial t{i};
        Host host(t);
        std::printf("%u",i);
        host.Join(t);
        host.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmjoin
