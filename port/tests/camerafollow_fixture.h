#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
struct ActorPose {
    float w,x,y,z;
    Vector3 position;
};

inline ActorPose Logical(const Trial& t,U index) {
    const auto point=t.Unit(index);
    switch ((t.n/5)%4) {
    case 0: return {1,0,0,0,point};
    case 1: return {.5f,.5f,.5f,.5f,point};
    case 2: return {.8f,.36f,-.48f,0,point};
    default:return {.5f,-.5f,-.5f,.5f,point};
    }
}
inline ActorPose Skeleton(const Trial& t,U index,bool root) {
    return root ? ActorPose{.8f,.6f,0,0,t.Unit(index)+Vector3{10,1,2}} :
                  ActorPose{.5f,.5f,-.5f,-.5f,t.Unit(index)+Vector3{3,10,-1}};
}
constexpr Vector3 previousOffset{8,-2,-4};

template<class Follow> void Track(Follow& d,const Trial& t) {
    const int bone=int(t.n%3)-1;
    const float duration=t.n%7 ? 1.f : 0.f;
    const float turn=(t.n%5)*.5f;
    if (t.n%2) d.Select(2,0,true);
    d.Subjects(0,t,bone,duration,turn);
    d.Report();
    d.Subjects(5,t,bone,duration,turn);
    d.Report();
    float elapsed=0;
    for (float phase:{.125f,.375f,.75f,1.f,1.25f}) {
        d.Frame(t.Time()+phase,phase>1 ? 1.f : phase,phase-elapsed);
        elapsed=phase;
    }
}
} // namespace camfocus
