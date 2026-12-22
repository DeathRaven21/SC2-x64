#pragma once
#include "decalinfo_fixture.h"

namespace decalcopy {
using namespace decalinfo;
inline U Tick(U i,U j) { return ((i%2 ? 10-j:j)+i)*0xd13c497u; }
inline U Member(U i,U j,U k) { return (i+3*j+7*k)%13; }
inline U Count(U i,U j) { return (i+5*j)%17; }
template<class F> int Cases(int argc,char** argv,F test) {
    unsigned n=argc>1 ? std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        decal::h=2166136261u;
        test(Data{i});
        decal::Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace decalcopy
