#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdlib>

namespace transportpoints {
using U=unsigned;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Item { int index;float x,y,z,value; };
static_assert(sizeof(Item)==20);
struct Sample {
    U size,index,extra,capacity;
    std::array<Item,19> points;
    explicit Sample(U i,floats::Random& rng) {
        size=i%12;
        index=(i/12)%(size+1);
        extra=i/9%5;
        capacity=(i&16) ? size+7:size;
        for (auto& p:points)
            p={int(rng.Next()),rng.Value(),rng.Value(),rng.Value(),rng.Value()};
        points[0].x=-0.f;
        points[1].value=floats::FromBits(1);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    floats::Random rng{0x6a86f0};
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Sample sample(i,rng);
        Driver::Exercise(sample);
        std::putchar('\n');
    }
    return 0;
}
} // namespace transportpoints