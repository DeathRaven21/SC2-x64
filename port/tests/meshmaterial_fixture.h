#pragma once
#include "unitmaterial_fixture.h"

namespace meshmaterial {
using namespace unitmaterial;
constexpr unsigned MaxCount=192;
struct Sample {
    U n=serial%MaxCount,seed=serial+0x9e8330;
    int budget=serial%5==0 ? 0 : serial%5==1 ? 1 : int(n);
    U Key(U index) {
        seed=214013*seed+2531011;
        switch (serial/MaxCount) {
        case 0: return (seed>>16)%4;
        case 1: return index;
        case 2: return n-index;
        case 3: return seed;
        case 4: return 2;
        default: return (seed>>16)%11;
        }
    }
};
inline std::string Name(U slot,U index) {
    return (index%2?"LongSamplerName_for_texture_":"s")+std::to_string(slot*8+index);
}
inline void Value(U value) { std::printf("%02x",value); }
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1536;
    for (serial=0;serial<n;++serial) {
        std::printf("%u ",serial);
        Driver::Copy(Input{});
        std::putchar(' ');
        Driver::Sort(Sample{});
        std::putchar('\n');
    }
    return 0;
}
} // namespace meshmaterial
