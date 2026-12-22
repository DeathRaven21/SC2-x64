#pragma once
#include "gsmreceive_fixture.h"

namespace gsmpending {
using gsmreceive::Byte;
using gsmreceive::Bits;
using gsmreceive::Check;
using gsmreceive::U;
constexpr unsigned long long timestamp=0x12345678acbd9012ull;
struct Trial {
    U i;
    U R(U index) const { return Bits(i,index); }
    bool Installed() const { return (i%19)!=4; }
    U Phase() const { return (i/5)%3; }
    U Mode() const { return (i/13)%4; }
    bool Report() const { return i%7<4; }
    bool Pending() const { return i%11!=7; }
    bool Uid() const { return i%3!=2; }
    bool Accept() const { return i%8!=5; }
    bool Duplicate() const { return i%11==0; }
    U Player() const { return i%3+24; }
    U Reason() const { return R(33); }
    U Kind() const {
        constexpr U types[]={0x83,0x86,0x87,0x70,0x71};
        return types[i%5];
    }
};
inline void Sent(U key,const char* bytes,U count) {
    std::printf(" to%u",key);
    gsmreceive::Sent(bytes,count);
}
inline void Report(bool success,U reason,bool manager) {
    std::printf(" notify%u.%u.%u",success,reason,manager);
}
inline void State(U phase,bool closed,bool registered,bool hasRoute,bool hasTimer,bool hasId,U established) {
    std::printf(" state%u.%u.%u.%u.%u.%u.%u",phase,closed,registered,hasRoute,hasTimer,hasId,established);
}
template<class Host> int Run(int argc,char** argv) {
    unsigned count=argc>1?std::atoi(argv[1]):1024;
    for (unsigned i=0;i<count;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u",i);
        Host host(t);
        host.Connect(t);
        host.Show(t);
        host.Request(t);
        host.Show(t);
        host.Disconnect(t);
        host.Show(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmpending
