#pragma once
#include "buildprogress_fixture.h"

namespace factorybuild {
using namespace buildprogress;
constexpr U orderCount=8;
constexpr U types[orderCount]{2,2,24,2,4,2,24,2};
inline unsigned RallySize(U n,bool second) {
    return second ? (n>>3)%9 : (n*5+3)%9;
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Sample q(n);
        q.building=true;
        q.masks[7]=n%4==0?2:0;
        q.masks[8]=n%4==1?2:0;
        q.masks[9]=n%7>=4?28:0;
        Driver d(q);
        d.New();
        d.Inspect();
        if (n%5==2) d.Forward();
        else for (U tick=0;tick<17;++tick) {
            int delay=d.Execute(tick);
            Show(U(delay));d.Inspect();
            if (delay<0 || (n%12==5 && tick==1)) break;
        }
        d.Drop();
        d.Inspect();
        d.Trace();
    }
    return 0;
}
} // namespace factorybuild
