#pragma once
#include "skirmres_fixture.h"
namespace skirmteam {
using skirmres::U;
using skirmres::Value;
using skirmres::Bits;
constexpr U Armies=4;
constexpr U Ordinals[]{43,64,127,202};
struct Trial {
    U i;
    U Count() const { return i%7; }
    U At(U j) const { return (j*3+i/7)%Armies; }
    U Mask(U j) const { return (i+j*5)%16; }
    bool Active(U j) const { return j==0 || (i+j)%7!=0; }
    bool HasStrategy(U j) const { return j==0 || (i+j)%5!=2; }
    float X(U j) const { return (i&2) ? float(j):j%2 ? -0.f:0.f; }
};
template<class T> int Cases(int argc,char** argv) {
    const U n=argc>1 ? U(std::atoi(argv[1])):256;
    T f;
    for (U i=0;i<n;++i) {
        Trial t{i};
        f.Prepare(t);
        for (U j=0;j<Armies;++j) f.Query(t.X(j));
        for (U j=0;j<6;++j) {
            Value(j);
            f.Damage(Ordinals[(i+j)%Armies]);
            f.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace skirmteam
