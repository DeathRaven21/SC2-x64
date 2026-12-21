#pragma once
#include "physconst_fixture.h"

namespace physconst {
struct BodyFields {
    float data[23]{};
    explicit BodyFields(U i) {
        floats::Random rng{0x7859a0+i};
        for (auto& f:data) f=i%3?rng.Value():rng.Finite();
    }
    void CheckLoaded(U i,bool inPlace) const {
        BodyFields expected(i);
        for (U k=1;k<=3;++k) expected.data[k]=inPlace?float(k+20):1.f;
        Check(!std::memcmp(data,expected.data,sizeof data));
        floats::Print(data);
    }
};
} // namespace physconst
