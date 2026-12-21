#pragma once
#include "simarmy_fixture.h"
#include <algorithm>
#include <vector>

namespace reconkey {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    U Count() const { return i%17; }
    U Size() const { return i%11; }
    U Id(U j) const {
        const U ids[]{0,0x80000000,0xffffffff,i*0xac02fb7du,0x80000000};
        return ids[(i+j*3)%5];
    }
    U Owner(U j) const { return (i+j)%3; }
    U Contact(U j) const { return (i/2+j*3)%4; }
    std::vector<U> Order() const {
        std::vector<U> v;
        for (U j=0;j<Count();++j) v.push_back(j);
        std::stable_sort(v.begin(),v.end(),[&](U a,U b){return Id(a)<Id(b);});
        return v;
    }
};
} // namespace reconkey
