#pragma once
#include "simload_fixture.h"

namespace simcargo {
using namespace simload;
enum Selection : U { All,ThisUnit,OtherCarrier,Blocked,Reposition,Linked,Fixed,CountTrips };
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):96;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        trial.ids[0]=1037;trial.ids[1]=1038;
        Map map(i);map.count=2;
        map.start[1]=map.goal[0];
        auto selection=Selection((i+i/CountTrips)%CountTrips);
        Client world(trial,map,map.start[1],i%4==1?Moving:Ordered,3.f,true);
        auto advance=[&](char phase) {
            for (U frame=0;frame<2048;++frame) {
                std::printf("%u.%c%u ",i,phase,frame);
                if (!world.Tick(frame)) return;
            }
            Check(false);
        };
        advance('L');
        Check(world.Loaded());
        world.Unload(selection,Point(5+i%6,20+i%9));
        advance('U');
        Check(world.Loaded()==(selection==OtherCarrier || selection==Blocked));
        Show(world.Loaded());
        world.End();
    }
    return 0;
}
} // namespace simcargo
