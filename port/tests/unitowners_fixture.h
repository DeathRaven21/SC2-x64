#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace unitowners {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Value(U v) { std::printf(" %x",v); }
struct Plan {
    U i;
    bool Present(U slot) const { return ((i*0x45d9f3bU+0x794c10u)>>(slot%31))&1; }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver test;
        Plan d{i};
        std::printf("%u",i);
        test.Components(d);
        test.VirtualOwners(d);
        test.Links(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitowners
