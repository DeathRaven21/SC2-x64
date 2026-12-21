#pragma once
#include "simbeat_fixture.h"

namespace skirmqueue {
using namespace simbeat;
constexpr U count=10;
template<class System> int Cases(int argc,char** argv) {
    U cases=argc>1 ? unsigned(std::atoi(argv[1])):256;
    for (U i=0;i<cases;++i) {
        Trial v(i);
        v.changed=v.destroyed=v.retire=v.listen=0;
        v.tick=i%13 ? i%6:~2u;
        v.flags=32|(i%31 ? 1u:0u)|(i%19 ? 0u:8u)|(i%17 ? 0u:16u);
        System world(v);
        // Exercise both cooldown paths, including same-tick retries and
        // wrap through zero, with a tiny queue and a reallocated one.
        const U n=1+i%count;
        for (U j=0;j<n;++j) {
            world.Request(j);
            world.Request(j);
        }
        world.TraceQueue();
        for (U step=0;step<25;++step) {
            std::putchar('|');
            if (step==1 && i%5==1) world.Expire(0);
            if (step==4 && i%5==2) world.Expire(1%n);
            if (step==7 && i%5==3) world.Expire(2%n);
            if (step==16 && i%5==4)
                for (U j=0;j<n;++j) world.Expire(j);
            world.Active((i+step)%3!=0);
            if (step%4==2) world.Direct();
            else world.Advance(step%3);
            if (step<5) world.Request(0);
            else if (i%4==1 || step>=17) world.Request((step+i)%n);
            else if (i%4==2) world.Request(n-1);
            if (step==21) for (U j=0;j<n;++j) world.Request(j);
            world.TraceQueue();
        }
        if (i%2) for (U j=0;j<n;++j) world.Expire(j);
        world.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmqueue
