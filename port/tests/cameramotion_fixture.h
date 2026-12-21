#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
constexpr Vector3 delta{8,4,-12};

template<class Motion> void Frames(Motion& d,Trial t) {
    t.seconds=1;
    switch ((t.n/4)%6) {
    case 0: d.FocusPosition(t.point,1);break;
    case 1: d.FocusBounds(t.box,1);break;
    case 2: d.Move(t);d.Rates(.25f,-1.5f);break;
    case 3: d.Select(15,1,true);break;
    case 4: d.Select(1,1,true);break;
    case 5: d.FocusEntity(1);break;
    }
    d.Report();
    float elapsed=0;
    for (float phase:{.125f,.375f,.625f,.875f,1.f}) {
        if (phase==.625f && t.n&1) d.Expire(0);
        d.Frame(t.Time()+phase,phase,phase-elapsed);
        elapsed=phase;
    }
}
} // namespace camfocus
