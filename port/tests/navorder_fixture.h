#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace navorder {
using U=std::uint32_t;
constexpr U capacity=137;
inline void Out(U i) { std::printf("%x,",i); }
inline void Id(U i) {
    const char* digits="0123456789abcdef";
    if (i>=capacity) std::abort();
    std::putchar(digits[i>>4]);std::putchar(digits[i&15]);
}
struct Trial {
    U n,seed,initial,fill;
    struct Data { U size,x,z,gx,gz; } data[capacity];
    explicit Trial(U i) {
        floats::Random r{0xb39b40u+i*7919u};
        n=i%capacity;seed=r.Next();initial=r.Next()%(n+1);fill=r.Next();
        auto value=[&] {
            if (i%7==0) return r.Next();
            if (i%7==1) return 0x7f800000u|(r.Next()&0x807fffffu);
            if (i%7==2) return floats::Bits(1.f);
            return floats::Bits(float(int(r.Next()%17)-8));
        };
        for (U j=0;j<n;++j)
            data[j]={r.Next()%(i%3?13:256),value(),value(),value(),value()};
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<cases;++i) {
        std::printf("%u ",i);
        Trial d(i);
        Driver t(d);
        t.Grow(d);
        t.Sort(d);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navorder
