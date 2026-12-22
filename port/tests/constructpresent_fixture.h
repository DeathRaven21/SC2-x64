#pragma once
#include "selectionbar_fixture.h"

namespace worldselect {
struct PresentPlan : SelectionCase {
    explicit PresentPlan(U n):SelectionCase(n),pad(n%5<2),point(n%7!=5),held(n%4==2),
        attached(n%6!=4),hidden(n%13==4),forced(n%3==1),accepted(n%2!=0) {}
    bool pad,point,held,attached,hidden,forced,accepted;
};

inline void Submit(U mask) { std::printf(" select%08x",mask); }
inline void Tabs() { std::printf(" tabs"); }
inline void Radio(U checked,U notify) { std::printf(" first%u%u",checked,notify); }
inline void Reset() { std::printf(" reset"); }
inline void Hotkeys() { std::printf(" keys"); }
inline void Strip(U id,U offset) { std::printf(" strip%u:%u",id,offset); }
inline void Radial(U id,U offset) { std::printf(" radial%u:%u",id,offset); }
inline void Cycle(U id,U step) { std::printf(" cycle%u:%u",id,step); }
inline void Snapshot(U builders,U selected,bool active,bool visible,U offset) {
    std::printf(" [%08x %u %u%u %u]",builders,selected,active,visible,offset);
}
} // namespace worldselect
