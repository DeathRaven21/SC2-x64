#pragma once
#include "skirmidle_fixture.h"

namespace skirmform {
using skirmres::Value;
using skirmres::U;
using skirmres::Bits;
constexpr const char* pattern="Example Long Platoon Template";
struct Case {
    U i;
    bool Pool() const { return i%13!=4; }
    bool Found() const { return i%7!=1; }
    U Plan() const { return i%38; }
    U Alternate() const { return i%5 ? (i+5)%38:38; }
    bool Change() const { return i%2; }
    bool Announce() const { return i%3!=1; }
    bool Fail() const { return i%3!=2; }
    int Min() const { return int(i%5); }
    int Max() const { return int((i/4)%4); }
    U Limit() const { return (i/5)%3; }
    U Position(U j) const { return 10+(j*5+i)%21; }
    bool SameBase(U j) const { return (i+j)%5==0; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Driver f(Case{i});
        f.Default();
        for (U j=0;j<3;++j) {
            f.Sweep();
            f.Snapshot();
        }
        f.Finish();
        f.Final();
        std::putchar('\n');
    }
    return 0;
}
}
