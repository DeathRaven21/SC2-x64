#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <array>
#include <memory>

namespace pickupsort {
using U=unsigned;
constexpr U actors=24,capacity=103;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Row {
    U index;
    float distance;
};
struct Trial {
    U size,budget;
    float mass[actors][4];
    Row items[capacity];
    Trial(U i,floats::Random& rng) {
        size=i%capacity;
        budget=i/7%3==0 ? 0:i/7%3==1 ? 1:size;
        U mode=i/capacity%6;
        for (U j=0;j<actors;++j) {
            for (float& v:mass[j]) v=(rng.Next()%9+1)*0.25f;
            if (mode<3) std::fill(mass[j],mass[j]+4,1.f);
        }
        for (U j=0;j<size;++j) {
            items[j].index=rng.Next()%(mode==5?4:actors);
            items[j].distance=mode==0?3.f:mode==1?float(j):mode==2?float(size-j):float(rng.Next()%7);
        }
    }
};
inline void Record(U id,float distance) {
    std::printf("%u.",id);
    floats::Print(distance);
}
template<class T> int Run(int argc,char** argv) {
    auto sorter=std::make_unique<T>();
    floats::Random rng{0x700010};
    U n=argc>1 ? U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        Trial t(i,rng);
        std::printf("%u ",i);
        sorter->Exercise(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pickupsort
