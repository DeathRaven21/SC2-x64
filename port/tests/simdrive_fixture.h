#pragma once
#include "simnav_fixture.h"

namespace simdrive {
using namespace simnav;
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        Map map(i);
        Driver world(trial,map);
        for (U j=0;j<map.count;++j) world.Begin(j,map.start[j],map.goal[j]);
        for (U frame=0;frame<512;++frame) {
            std::printf("%u.%u ",i,frame);
            world.Advance(1);
            std::putchar('/');
            bool running=false;
            for (U j=0;j<map.count;++j) running|=world.Record(j);
            std::putchar('\n');
            if (!running) break;
        }
    }
    return 0;
}
} // namespace simdrive
