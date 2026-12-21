#pragma once
#include "influence_fixture.h"

namespace teamselect {
using influence::U;
using influence::S;
using influence::Bits;
using influence::Require;
constexpr U count=8;
inline void Show(U value) { std::printf("%x,",value); }
struct Trial {
    U i;
    U Self() const { return i%count; }
    bool Weak() const { return (i/3)&1; }
    bool Human(U j) const { return (i+3*j)%7==3; }
    bool Ally(U j) const { return j==Self() || (i+j*11)%5==1 || i%13==1; }
    bool Neutral(U j) const { return !Ally(j) && (i+2*j)%11==2; }
    bool Dead(U j,U step) const { return (i+j+step)%13==6; }
    float X(U j) const { return float(j*5+3); }
    float Z(U j) const { return float(2+(i*j*7)%37); }
    S Score(U j,U step) const {
        if (i%9==1) return 0;
        return S(int((j*11+i*3+step*17)%73)-(i%4==1 ? 50:7));
    }
    U InitialTarget() const { return i%8==3 ? 0:~0u; }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial trial{i};
        Driver world(trial);
        world.Begin();
        for (U step=0;step<4;++step) {
            for (U j=0;j<count;++j) world.Set(j,trial.Dead(j,step),trial.Score(j,step));
            world.Tick(step);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace teamselect
