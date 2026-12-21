#pragma once
#include "worldplace_fixture.h"

namespace worldselect {
struct PreviewPlan {
    float price[2],available[2],multiplier[2][2],number;
    bool nearby;
    explicit PreviewPlan(U i) : price{25,12.5f},
        available{float((i/5)%7)*25.f,float((i/13)%9)*12.5f},
        multiplier{{1,.5f},{.25f,1.5f}},number{float(1+(i/17)%4)},nearby(i%31==0) {}
};
inline void PreviewPoint(const PlacePlan& e,float* p) {
    // Independent multiples of a raw site, an aligned sample, and a
    // nearby resource beyond the initial footprint.
    std::memcpy(p,e.index%3==1?e.final:e.point,3*sizeof(float));
    if (e.index%3==2) {
        p[0]=float(int(p[0]))+.5f;
        p[2]=float(int(p[2]))+.5f;
    }
}
} // namespace worldselect
