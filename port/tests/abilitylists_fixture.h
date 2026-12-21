#pragma once
#include "jumpser_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace abilitylists {
using namespace jumpser;
struct Sample {
    U id,size,at,n,capacity,index,other,room;
    explicit Sample(U i):id(i),size(i%9),at((i/9)%(size+1)),n((i/17)%7),
        capacity((i&32)?size+9:size),index(size && i%3?(i*7)%size:~0u),
        other((i/7)%11),room((i&8)?other+18:other) {}
    U Owner(U i) const { return (id*37+i*i*13+i*2)%5; }
};
inline void Label(const std::string& s,bool enabled) {
    std::printf("%u%c",unsigned(s.size()),enabled?'+':'-');
    for (unsigned char c:s) std::printf("%02x",c);
    std::putchar('.');
}
inline void Member(U i) { Check(i<64);std::printf("%02x",i); }
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u ",i);
        Driver d;
        d.Exercise(Sample(i));
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace abilitylists