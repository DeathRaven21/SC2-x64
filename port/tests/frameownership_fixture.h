#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace frameownership {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"frameownership %d\n",line); std::abort(); }
}
struct Trace {
    U disposed=0,freed=0;
    void Print(U count) const { std::printf(" %u/%u/%u",count,disposed,freed); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Driver::Compare(i%5,(i/3)%5,i);
        for (U mode=0;mode<7;++mode) Driver::Owners(i,mode);
        Driver::Unlink(1+i%8,i/3%8,i&1);
        std::puts("");
    }
    return 0;
}
} // namespace frameownership
