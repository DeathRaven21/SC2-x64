#pragma once
#include "float_fixture.h"
#include <array>
#include "addweapon_script.h"

namespace addweapon {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"addweapon line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)
struct Sample {
    U count,wait,manual,toggle;
    float rate,seconds;
    bool hold;
    explicit Sample(U i) :
        count(i%9+1),wait((i*197)&~1u),manual((i*291)&~1u),toggle(i%9),
        rate(1.25f*float(1+i%8)),seconds(.05f*float(i%10)),hold(i&1) {}
};
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    T test;
    test.Vectors();
    for (U i=0;i<n;++i) {
        test.Run(Sample(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace addweapon
