#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace attackslots {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;
inline void Require(bool ok) { if (!ok) std::abort(); }
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    floats::Random random{0x6a00b0};
    U n=argc>1 ? U(std::atoi(argv[1])):2048;
    static constexpr U special[]{0,0x80000000,1,0x807fffff,0x7f800000,0xff800000,
                                  0x7fc12345,0x7fa54321,0xffc67890,0x3f800000};
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        U value=i<std::size(special) ? special[i]:random.Next();
        Print(d.Angle(value,0));
        Print(d.Angle(value,1));
        U count=i%17;
        U from=random.Next()%(33-count);
        U to=random.Next()%(33-count);
        std::array<typename Driver::Slot,32> slots{};
        for (auto& s:slots) s=random.Next();
        d.Copy(slots.data(),from,to,count,value);
        for (auto s:slots) Print(U(s));
        std::putchar('\n');
    }
    return 0;
}
} // namespace attackslots