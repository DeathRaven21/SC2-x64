#pragma once
#include "entityser_fixture.h"
#include <cmath>

namespace carrierpair {
using namespace entityser;

// C05 checkpoint 170. The physical anchor and direction are shared by
// an idle UCS0901 and its eleven stored aircraft. The quaternion is
// reconstructed from the observed heading. We vary root order, child
// layer and count. The explicit removal control isolates the effect of
// unregistering attached agents before the first planner tick.
constexpr float base=31.5f,x=476.49029541015625f,z=862.9019775390625f;
constexpr float qw=.7733384370803833f,qy=-.63399338722229f;
constexpr U limit=12;
struct Case {
    U count,layer;
    bool unregisterCargo,childFirst;
    explicit Case(U i):count((i&1)?2:limit),layer((i&2)?16:1),unregisterCargo(i&4),childFirst(i&8) {}
    U Root(U n) const { return childFirst?(n+1)%count:n; }
};
inline U Id(U j) { return j ? 1048684+j:1048669; }

inline U Raw(float v) {
    U u;
    std::memcpy(&u,&v,4);
    return u;
}
inline float Float(U u) {
    float v;
    std::memcpy(&v,&u,4);
    return v;
}
inline void Agent(U j,U mode,U bucket,U radius,U px,U pz,U dirx,U dirz,U speed,U dx,U dz) {
    std::printf(" %u:%u:%u:%08x:%08x:%08x:%08x:%08x:%08x:%08x:%08x",
                j,mode,unsigned(bucket!=0xffff),radius,px,pz,dirx,dirz,speed,dx,dz);
}
inline void StepCheck(const Case& d,U dx,U dz) {
    const auto size=std::hypot(Float(dx),Float(dz));
    if (d.unregisterCargo || d.layer==16) Check(size==0);
    else {
        Check(std::fabs(size-4.5f)<.000005f);
        if (d.count==limit) {
            // The real C05 carrier's first displacement after reload.
            Check(dx==Raw(-.882471621f) && dz==Raw(-4.412624359f));
        }
    }
}
} // namespace carrierpair
