#pragma once
#include "simload_fixture.h"

namespace staging {
using namespace simload;
enum Approach : U { Clear,Delayed,Unreserved,Cancelled,Submerged,Follow,Busy,CountApproaches };

template<class Client> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        trial.ids[0]=1037;trial.ids[1]=1038;trial.ids[2]=1039;
        Map map(i);map.count=2;
        map.start[1]=map.goal[0];
        auto mode=Approach((i+i/CountApproaches)%CountApproaches);
        Client world(trial,map,map.start[1],Manual,3.f,true);
        world.Prepare(mode,i);
        bool done=false;
        for (U frame=0;frame<1536;++frame) {
            std::printf("%u.%u ",i,frame);
            world.Update(mode,frame);
            if (!world.Tick(frame)) { done=true;break; }
        }
        Check(done);
        Check(world.Loaded()==(mode!=Unreserved && mode!=Cancelled && mode!=Submerged));
        world.Finish();
        Show(world.Loaded());
        world.End();
    }
    return 0;
}
} // namespace staging
