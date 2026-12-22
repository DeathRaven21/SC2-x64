#pragma once
#include "gsmpending_fixture.h"

namespace gsmjoined {
using gsmpending::U;
using gsmpending::Byte;
using gsmpending::Check;
using gsmpending::Sent;
using gsmpending::timestamp;
constexpr U addr=0xc0000281;
constexpr unsigned short port=61357;
constexpr unsigned long long platform=0x73489123eafed002ull;

struct Trial {
    U i;
    U Mode() const { return 1+i%3; }
    bool Pending() const { return i%17!=5; }
    bool Attached() const { return Mode()!=3 || (i/3)%2!=0; }
    bool Connector() const { return i%11!=7; }
    U Local() const { return 17; }
    U Remote() const { return 16+i/6%3; }
    U Host() const { return 91; }
    bool Launch() const { return i%5==1; }
    bool Validate() const { return i%2==1; }
    bool Report() const { return i%7!=3; }
};
inline void Endpoint(bool connect,unsigned long long address,U p) {
    std::printf(" endpoint%u.%llx.%u",connect,address,p);
}
inline void State(U phase,U state,U local,U count,bool hostTimer,bool hostId,bool peerTimer,bool peerId,
                  bool range,bool connected) {
    std::printf(" state%u.%u.%u.%u.%u.%u.%u.%u.%u.%u",phase,state,local,count,hostTimer,hostId,
                peerTimer,peerId,range,connected);
}

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u",i);
        Host h(t);
        h.Join(t);
        h.Show(t);
        h.Advertise(t);
        h.Show(t);
        h.Finish(t);
        h.Show(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmjoined
