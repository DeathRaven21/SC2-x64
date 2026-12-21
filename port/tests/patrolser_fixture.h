#pragma once
#include "cmdmoveser_fixture.h"

namespace patrolser {
using cmdmoveser::U;
using cmdmoveser::Check;
using cmdmoveser::Radius;
struct Values {
    U goal[9]{},box[15]{};
    explicit Values(U n) {
        for (U i=0;i<8;++i) goal[i]=(n*1619+i*13)%97-40;
        goal[8]=1u<<(n%5);
        for (U i=0;i<15;++i) box[i]=floats::Bits(float(int(n*31+i*17)-300)*.125f);
    }
    void CheckData(void* nav,void* shape) const {
        Check(!std::memcmp(nav,goal,sizeof goal) && !std::memcmp(shape,box,sizeof box));
    }
};
} // namespace patrolser
