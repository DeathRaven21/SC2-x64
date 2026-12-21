#pragma once
#include "actorser_fixture.h"

namespace armser {
using actorser::Check;
using actorser::Emit;
using actorser::U;
struct Sample : actorser::Sample {
    explicit Sample(actorser::Sample s) : actorser::Sample(s) {}
    U Count() const { return 1+k%5; }
    U Bits(U i) const { return (k*199+37*i+1)*0x1ef1b13u; }
    bool Bit(U i,U bit) const { return (Bits(i)>>bit)&1; }
    U Bones(U i) const { return (Bits(i)>>10)%9; }
    int Priority(U i) const { return int((Bits(i)>>20)%3)-1; }
    int Aim(U i) const { return int((Bits(i)>>18)%16)-2; }
    float Angle(U i,U j) const { return float(int((Bits(i)>>(j+3))%257)-128)*.015625f; }
    int Index(U i,U j) const { return int((Bits(i)>>(j+4))%32)-2; }
    U Data(U i,U j) const { return Bits(i+31*j); }
};
} // namespace armser
