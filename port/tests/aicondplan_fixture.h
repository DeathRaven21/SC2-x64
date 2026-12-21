#pragma once
#include "influence_fixture.h"

namespace aicondplan {
using namespace influence;
inline constexpr const char* names[]{"INITIAL","home","initial","outpost"};
struct Plan {
    U n;
    bool Bit(U i) const { return (n>>i)&1; }
    bool Active(U k) const { return Bit(k); }
    bool Engineer(U k) const { return Bit(4+k); }
    bool Naval(U k) const { return (n+k)%3==1; }
    U Deposits(U k) const { return (n+3*k)%5; }
    U Built(U k) const { return (n/3+k)%3; }
    U Allied(U k) const { return (n/7+k)%4; }
    U Cell(U k) const { return (n+5*k)%16; }
    U Radar() const { return n%13 ? 200:0; }
    U LOS() const { return n%23 ? 205:0; }
    U Tick() const { return 200+n%11; }
    int Age() const { return int(n%8)-1; }
    const char* Flag() const {
        constexpr const char* keys[]{"first","FIRST","second","","this-is-a-very-long-flag","third"};
        return keys[n%6];
    }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U n=0;n<count;++n) {
        Plan p{n};
        for (U i=0;i<16;++i) {
            auto scores=d.ScoresAt(i,1);
            scores.observed[7]=S((i==p.Cell(1) && p.Bit(6)) ? 10:0);
            scores.observed[8]=S(i==p.Cell(1) ? (p.Bit(7) ? -10:0):0);
            scores.assigned[8]=S(i==p.Cell(2) && p.Bit(8) ? 11:0);
            d.ScoresAt(i,2).observed[8]=333;
        }
        d.Configure(p);
        for (int kind:{23,37,38,50,51,52}) std::putchar(d.CheckRule(kind,p) ? '1':'0');
        std::printf(" %d %d\n",d.Pick(false),d.Pick(true));
    }
    return 0;
}
} // namespace aicondplan
