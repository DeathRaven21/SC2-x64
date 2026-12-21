#pragma once
#include "influence_fixture.h"

namespace skirmturn {
using namespace influence;
constexpr const char* keys[]={"INITIAL","WEST","initial"};
struct Trial {
    U i;
    U Bases() const { return i%4; }
    bool Deposit(U j) const { return (i/4+j)%4==0; }
    bool Active(U j) const { return (i/8+j)%5!=0; }
    Point Position(U j) const { return {float(16+64*j),float(j+4),48}; }
    Point Target() const { return Position((i/7)%3); }
    U Leader() const { return i%6==2 ? ~0u:1u; }
    U Scouts() const { return i%3; }
    int TargetCounter() const { return i%7 ? 29-int(i%4):0; }
    int LeaderCounter() const { return i%9 ? 299-int(i%3):0; }
    int DangerCounter() const { return i%11 ? int(i%8):0x7ffffffe; }
    int Threat(U j) const { return int((i*5+j)%17)-4; }
};
inline U Visible(float x,float z,U mask,U tick) {
    return ((U(x)+U(z)+tick)%3)==0 ? mask:0;
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):384;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Driver d(t);
        d.ScoresAt(0,1).observed[0]=i%5 ? -2:1;
        for (U j=0;j<t.Bases();++j) {
            int cell=d.Index(t.Position(j));
            auto own=d.ScoresAt(cell,1);
            own.observed[9]=-18;
            own.observed[5]=-20;
            auto enemy=d.ScoresAt(cell,0);
            enemy.observed[0]=S(t.Threat(j));
            enemy.observed[4]=40;
        }
        for (U k=0;k<10;++k) {
            d.Tick(i*100+k*10+(k%5 ? 1:2));
            std::puts("");
        }
    }
    return 0;
}
} // namespace skirmturn
