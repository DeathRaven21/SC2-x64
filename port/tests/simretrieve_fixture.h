#pragma once
#include "simrefuel_fixture.h"

namespace retrieve {
using namespace refuel;
enum Trip : U { Together,Late,Diving,Submarine,LeftFirst,SecondPassenger,CountTrips };

template<class World> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial t(i);
        t.flags=1;t.beat=t.tick=0;t.armies=1;
        t.dead=t.retire=t.changed=t.destroyed=t.listen=0;
        t.ids[0]=1037;t.ids[1]=1038;t.ids[2]=1039;
        Map map(i);map.count=2;map.start[1]=Point(14+i%15,5+i%6);
        Trip trip=Trip((i+i/CountTrips)%CountTrips);
        World world(t,map,map.start[1],Manual,3.f,true,true);
        world.Pickup(trip,i);
        bool done=false;
        for (U frame=0;frame<512;++frame) {
            std::printf("%u.%u ",i,frame);
            world.Observe(trip,frame);
            if (!world.Tick(frame)) { done=true;break; }
        }
        Check(done);
        world.FinishPickup(trip);
        world.Finish();
        world.End();
    }
    return 0;
}
} // namespace retrieve
