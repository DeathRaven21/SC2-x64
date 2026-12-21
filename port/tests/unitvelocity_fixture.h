#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace velocity {
using U=std::uint32_t;
using V=gpg::Vector3;
struct Case {
    V position,previous,velocity;
    float scale;
    U layer,move,weapons;
    bool motion,attacker;
};
template<class Test> int Run(int argc,char** argv,Test test) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    floats::Random rng{0x79c8e0};
    auto sample=[&] { return V{rng.Value(),rng.Value(),rng.Value()}; };
    for (U i=0;i<n;++i) {
        Case d{sample(),sample(),sample(),rng.Value(),1u<<(i%5),(i/5)%10,rng.Next()%32,
               i%3!=0,i%7!=0};
        if (i%13==0) d.velocity={floats::FromBits(0x7f80abcd),-0.f,floats::FromBits(0xff800000)};
        if (i%17==0) d.scale=0;
        if (i%31==0) d.previous=d.position;
        if (i%37==0) d.layer=0;
        test(d);
        std::puts("");
    }
    return 0;
}
} // namespace velocity
