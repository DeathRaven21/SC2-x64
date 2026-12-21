#pragma once
#include "buildprogress_fixture.h"

namespace cmdrepair {
using namespace buildprogress;
inline U StateFlags(U n) {
    return (n%19==7?1u<<17:0) | (n%11==3?1u<<2:0) | (n%15==4?1u<<3:0) |
           (n%23==1?1u<<6:0) | (n%17==5?1u<<14:0);
}
inline U Assistance(U n) { return n%3==0 ? 16 : n%3==1 ? (1u<<30):0; }
inline float Range(U n) { return n%4 ? 5.f:1.f; }
inline float X(U n) { return n%6==1?28.f:(n%4==3?20.f:16.f); }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):1024;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Sample q(n);
        q.building=n&1;
        q.repair=true;
        if (n%7==1) q.progress=1;
        q.masks[11]=n%3==1?2:0;
        Driver d(q);
        d.New();
        d.Inspect();
        for (U tick=0;tick<13;++tick) {
            if (n%13==0 && tick==1) d.Retarget(0);
            if (n%17==8 && tick==3) d.Retarget(1);
            if (n%11==8 && tick==5) d.Retarget(2);
            int delay=d.Execute(tick);
            Show(U(delay));d.Inspect();
            if (delay<0 || (n%12==5 && tick==0)) break;
        }
        d.Drop();
        d.Inspect();
        d.Trace();
    }
    return 0;
}
} // namespace cmdrepair
