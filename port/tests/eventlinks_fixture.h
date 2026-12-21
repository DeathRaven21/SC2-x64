#pragma once
#include "simarmy_fixture.h"
#include <map>

namespace eventlinks {
using simarmy::U;
using simarmy::Require;
struct Sample {
    U i;
    U Count() const { return i%10; }
    U Length(U n) const { return (i*3+n*5)%11; }
    U Pick(U n,U k) const { return ((i+5*n+3*k)^(k/2))%4; }
    int Key(U n) const {
        const int keys[]={13,-2,0,-2,3,-2147483647-1,2147483647,1,0};
        return keys[n];
    }
    std::map<int,U> Index() const {
        std::map<int,U> expected;
        for (U n=0;n<Count();++n) expected.emplace(Key(n),n);
        return expected;
    }
};
} // namespace eventlinks
