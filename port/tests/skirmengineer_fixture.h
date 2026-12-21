#pragma once
#include "skirmidle_fixture.h"

namespace skirmengineer {
using skirmres::Bits;
using skirmres::U;
using skirmres::Value;
struct Case {
    U i;
    bool Startup() const { return i%2; }
    U Plan() const { return 7+(i/2)%4; }
    U Storage() const { return (i/7)%10; }
    bool Announce() const { return (i/3)%2; }
    bool BaseFound() const { return i%5!=1; }
    bool HasBp() const { return i%13!=4; }
    U Count() const { return (i/3)%4; }
    const char* Id(U j) const {
        constexpr const char* ids[]{"Engineer","none","None","none","", "some-long-type-name","none"};
        return ids[(i+2*j)%7];
    }
    float Energy() const { return float(i%17)*1.25f; }
    float Mass() const { return float(i%41)*.8125f; }
    float Cost(U r) const { return (i%7+1)*(r ? .25f:.125f); }
    float Balance(U r) const { return float(i%(r ? 31:5))*.375f; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver f(Case{i});
        f.Defaults();
        f.Test();
        f.Idle(0);
        f.Trace();
        f.Perform();
        f.Trace();
        f.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmengineer
