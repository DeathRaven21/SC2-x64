#pragma once
#include "buildprogress_fixture.h"

namespace cmdupgrade {
using namespace buildprogress;
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Sample q(i);
        q.building=true;
        Driver d(q);
        d.New();
        d.Inspect();
        for (U tick=0;tick<10;++tick) {
            int delay=d.Execute(tick);
            Show(U(delay));d.Inspect();
            if (delay<0 || (i%6==5 && tick==1)) break;
        }
        d.Drop();
        d.Inspect();
        d.Trace();
    }
    return 0;
}
} // namespace cmdupgrade
