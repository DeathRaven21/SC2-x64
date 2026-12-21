#pragma once
#include "simload_fixture.h"

namespace simdeck {
using namespace simload;
enum Trip : U { Direct,Long,Full,Interrupted,Refuel,GoingUp,Wait,Total };
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial t(i);
        t.flags=1;t.tick=t.beat=0;t.armies=1;
        t.dead=t.retire=t.changed=t.destroyed=t.listen=0;
        t.ids[0]=1037;t.ids[1]=1038;
        Map map(i);map.count=2;
        map.start[1]=Point(14+i%15,5+i%6);
        auto trip=Trip((i+i/Total)%Total);
        Client world(t,map,map.start[1],Manual,3.f,true);
        world.Prepare(trip,i);
        bool done=false;
        for (U frame=0;frame<1024;++frame) {
            std::printf("%u.%u ",i,frame);
            // A ground navigator can keep trying to reach the occupied deck
            // indefinitely. Compare the game's response to an explicit abort.
            if (frame==512) world.Abort();
            world.Inspect(trip,frame);
            if (!world.Tick(frame)) { done=true;break; }
        }
        Check(done);
        world.Finish();
        Show(world.Loaded());
        world.End();
    }
    return 0;
}
} // namespace simdeck
