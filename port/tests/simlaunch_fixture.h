#pragma once
#include "simretrieve_fixture.h"

namespace launch {
using namespace retrieve;
enum Selection : U { All,Selected,Foreign,NoGuard,Reposition,Stationary,CountSelections };

template<class World> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial t(i);
        t.flags=1;t.beat=t.tick=0;t.armies=1;
        t.dead=t.retire=t.changed=t.destroyed=t.listen=0;
        t.ids[0]=1037;t.ids[1]=1038;t.ids[2]=1039;
        Map map(i);map.count=2;map.start[1]=Point(14+i%15,5+i%6);
        World world(t,map,map.start[1],Manual,3.f,true,true);
        auto selection=Selection((i+i/CountSelections)%CountSelections);
        world.Pickup(Together,i);
        U frame=0;
        while (world.Tick(frame++)) Check(frame<512);
        world.FinishPickup(Together);
        world.Launch(selection,Point(6+i%25,14+i%13));
        bool done=false;
        for (U j=0;j<512;++j) {
            std::printf("%u.%u ",i,j);
            world.ObserveLaunch();
            if (!world.Tick(frame++)) { done=true;break; }
        }
        Check(done);
        if (selection!=Foreign) {
            bool guard=selection!=NoGuard;
            if (guard) world.StartGuard();
            for (U j=0;j<24;++j) {
                if (guard) world.ObserveGuard();
                world.TraceFlight();
                Check(world.Tick(frame++)==guard);
            }
            if (guard) {
                world.StopGuard();
                Check(!world.Tick(frame++));
            }
            world.CheckLaunch();
        }
        world.EndLaunch(selection);
        world.Finish();
        world.End();
    }
    return 0;
}
} // namespace launch
