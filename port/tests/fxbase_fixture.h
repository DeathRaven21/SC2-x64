#pragma once
#include "fxvectors_fixture.h"

namespace fxbase {
using anires::U;
using anires::Check;

struct Record {
    U i;
    bool Scripted() const { return i%5!=0; }
    bool Managed() const { return i%7!=0; }
    bool Attached() const { return (i&2)!=0; }
    U Parent() const { return i%3; }
    int Army() const { return int(i*31u)-11; }
    int ParentBone() const { return int(i%29)-2; }
    int Bone() const { return int(i%37)-1; }
    float Value(U j) const { return float(int((i*287u+j*3571u)%239u)-119)*.125f; }
    void Fill(void* dest,U n) const {
        for (U j=0;j<n;++j) {
            auto value=Value(j);
            std::memcpy(static_cast<char*>(dest)+4*j,&value,4);
        }
    }
    void Verify(const void* p,U n) const {
        for (U j=0;j<n;++j) {
            auto value=Value(j);
            Check(!std::memcmp(static_cast<const char*>(p)+4*j,&value,4));
        }
    }
};
} // namespace fxbase
