#pragma once
#include "motionterrain_fixture.h"

namespace motionwater {
using namespace motionterrain;
struct Trial : Data {
    float rollDamping,rollStability,depth,dive,duration,crossing;
    U layer;
    std::uint64_t states;
    Vector3 speed,derivative,tilt;
    explicit Trial(U i):Data(i) {
        agent=false;
        rollDamping=Next()%9*.125f;
        rollStability=Next()%9*.125f;
        depth=Signed()*3;
        dive=Signed()*2;
        duration=Next()%5*.2f;
        crossing=Signed();
        U n=Next()%8;
        constexpr U types[]{1,6,7,8,9,3,4,5};
        movement=types[n];
        layer=(i%2) ? 1 : ((n<2 || i%9==4) ? 2:8);
        states=(std::uint64_t(Next()%4)<<10)|(std::uint64_t(Next()%5==0)<<46);
        speed={Signed(),Signed(),Signed()};
        derivative={Signed(),Signed(),Signed()};
        tilt={Signed(),Signed(),Signed()};
        if (i%3) {
            active=true;
            water=(i%2) ? 12.f:-1.f;
        } else if (i%11==0) {
            active=true;
            water=1;
            std::fill_n(heights,(dim+1)*(dim+1),256);
        }
    }
};
inline void Block(const void* data,U n) {
    for (U i=0;i<n;++i) {
        U v;
        std::memcpy(&v,static_cast<const char*>(data)+4*i,4);
        Word(v);
    }
}
template<class Driver> int Cases(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Trial trial(i);
        Word(i);
        d.Begin(trial);
        d.Layer();
        d.Trace();
        for (int j=0;j<3;++j) {
            d.Water();
            d.Trace();
        }
        std::puts("");
    }
    return 0;
}
} // namespace motionwater
