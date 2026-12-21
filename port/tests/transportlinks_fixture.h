#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>

namespace transportlinks {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Sample {
    U id,size,at,n,capacity,index;
    explicit Sample(U i):id(i),size(i%8),at((i/8)%(size+1)),n((i/13)%6),
        capacity((i&16) ? size+6:size),index(size && i%3 ? (i*7)%size:~0u) {}
    U Owner(U i) const { return (id*397+i*i*13+i*2)%5; }
};
inline void Pair(U index,U child) { std::printf(" %x.%x",index,child); }
inline void Member(U i) { Check(i<32);std::putchar('A'+i); }
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Driver d;
        d.Exercise(Sample(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace transportlinks