#pragma once
#include "../include/gpg/Geometry.h"
#include "float_fixture.h"
#include <limits>

namespace aigeom {
using gpg::Vector3;
using Total=unsigned long long;
using floats::Print;

template<class Driver> int Run(unsigned n) {
    floats::Random rng{0x651980};
    constexpr Total cases[]{0,1,0xffffffffull,1ull<<32,1ull<<63,~0ull,
        (1ull<<63)-1,(1ull<<63)+1025,(1ull<<63)+(1ull<<39)+1,
        (1ull<<63)+(1ull<<39)-1,0xf000000000000003ull};
    for (unsigned k=0;k<n;++k) {
        auto sample=[&]() {
            return k%3 ? rng.Value() : rng.Finite();
        };
        Vector3 a{sample(),sample(),sample()},b{sample(),sample(),sample()};
        switch (k%11) {
            case 0: b=a; break;
            case 1: a=b={-0.f,0.f,-0.f}; break;
            case 2: a={}; b={0,0,std::numeric_limits<float>::denorm_min()}; break;
            case 3: a={}; b={1e-20f,-1e-20f,1e-20f}; break;
            case 4: b={a.x,0,a.z}; break;
        }
        Driver::Between(a,b);
        Total totals[3];
        for (unsigned j=0;j<3;++j) {
            auto i=k*3+j;
            Total high=Total(rng.Next())<<32;
            totals[j]=i<sizeof(cases)/sizeof(*cases) ? cases[i] : high|rng.Next();
        }
        for (unsigned j=0;j<3;++j) {
            auto total=Driver::GetTotal(totals,j);
            static_assert(sizeof(total)>=10);
            unsigned words[3]{};
            std::memcpy(words,&total,10);
            Print(words);
            Print(float(total));
            Print(double(total));
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace aigeom
