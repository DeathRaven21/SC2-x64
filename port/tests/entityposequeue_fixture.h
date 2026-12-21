#pragma once
#include "scroller_fixture.h"

namespace posequeue {
using namespace scrollers;

template<class Driver> int Cases(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Record r(i,i*3%5);
        r.index=i%5;
        r.type=i%3==0?1:2;
        r.axis=i%3+1;
        if (!i) d.Remove(7);
        d.Add(r);
        if (i%2==0) d.Remove((i+3)%7);
        d.Tick(i);
        d.Pose(i*0x17d1u,(i+i/3)%3);
    }
    return 0;
}
} // namespace posequeue
