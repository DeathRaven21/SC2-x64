#pragma once
#include "entityser_fixture.h"

namespace econser {
using entityser::U;
using entityser::Check;
using entityser::Scalar;

struct Data {
    U i;
    U Count() const { return i%7; }
    bool HasSim() const { return (i&4)!=0; }
    bool Sharing() const { return (i&2)!=0; }
    bool HasStorage() const { return (i&1)!=0; }
    bool Direct() const { return i%3!=0; }
    U Army() const { return 0xf1147201u*i; }
    unsigned long long Total(U j) const {
        return 0x6000000100400023ull*(1+i+j*479);
    }
    float Demand(U j,U k) const { return Scalar(i+9*j+2*k); }
    float Available(U j,U k) const { return Scalar(i+9*j+2*k+1); }
    float Need(U j,U k) const { return Scalar(i+9*j+2*k+31); }
    float Storage(U k) const { return (k+1)*float(i+2)+.5f; }
    float Fraction(U j) const {
        float value=1;
        for (U k=0;k<3;++k) if (Demand(j,k)>0) {
            float x=Available(j,k)/Demand(j,k);
            if (!(x>value)) value=x;
        }
        return value;
    }
    void VerifyUse(U j,U k,float amount,float left) const {
        float n=Need(j,k),a=Available(j,k),actual=a>n?n:a;
        Check(amount==actual && left==(a>actual?a-actual:0.f));
    }
};
} // namespace econser
