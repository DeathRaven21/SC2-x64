#pragma once
#include "influence_fixture.h"

namespace aicondthreat {
using namespace influence;
struct Trial {
    U n;
    int Ring() const { return n%4; }
    int Value() const {
        constexpr int v[]{0,1,-2,20,60,-400,2048,16000,32767,32768,-32769,65536,4};
        return v[n%13];
    }
    int Target() const { return n%5==0 ? -1:int(n%3+1); }
    const char* Type() const {
        constexpr const char* names[]{"Land","Air","Overall","THREATTYPE_Naval","AntiSurface","Structures"};
        return names[(n/3)%6];
    }
    const char* Second(int kind) const {
        if (kind<41) return n%2 ? "Enemy":"Ally";
        return n%4 ? "Air":"";
    }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    Driver d;
    for (U i=0;i<16;++i) for (U j=1;j<=3;++j) {
        auto scores=d.ScoresAt(i,j);
        for (U key=0;key<10;++key) {
            scores.observed[key]=S((i*83+key*271+j*601)%1400-300);
            scores.assigned[key]=S((i+j+key)%71);
        }
    }
    for (U n=0;n<count;++n) {
        Trial t{n};
        auto center=d.Center((n*7)%16);
        for (int kind:{39,40,41,42}) std::putchar(d.Evaluate(t,center,kind) ? '1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace aicondthreat
