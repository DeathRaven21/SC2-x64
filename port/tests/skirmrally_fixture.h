#pragma once
#include "skirmidle_fixture.h"

namespace skirmrally {
using skirmres::Bits;
using skirmres::U;
using skirmres::Value;

struct Trial : skirmidle::Trial {
    float X() const { constexpr float dx[]{0,99,100,101,125,200};return 12.f+dx[i%6]; }
    float Z() const { return (i/6)%2 ? 13.f:12.f; }
    bool Capable() const { return i%13!=1; }
    bool Moving() const { return i%11!=1; }
    template<class T> void Put(T put) const {
        switch ((i/6)%6) {
        case 0: return;
        case 1: return put(0,0,0);
        case 2: return put(9,5,18);
        case 3: return put(140,0,140);
        case 4: put(22,7,22);return put(7,80,11);
        default: return put(-0.f,0,0);
        }
    }
};
template<class T>
int Cases(int argc,char** argv) {
    auto n=argc>1 ? U(std::atoi(argv[1])):128u;
    for (U j=0;j<n;++j) {
        T f(Trial{{j}});
        f.Run();
        f.Dump();
        f.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace skirmrally
