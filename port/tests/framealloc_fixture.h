#pragma once
#include "float_fixture.h"

namespace framealloc {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"framealloc line %d\n",line);std::abort(); }
}
inline void Print(U value) { std::printf(" %x",value); }
template<class Driver> int Cases(int argc,char** argv) {
    floats::Random r{0x8901f0};
    const U size=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<size;++i) {
        std::printf("%u",i);
        U n=i%51,shift=1+r.Next()%9;
        Driver::Back(r.Next()%64,n,shift,i);
        Driver::Alloc(n);
        Driver::Append(n);
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace framealloc
