#pragma once
#include "simload_fixture.h"

namespace simlandload {
using namespace simload;
enum Scenario : U { NoSlot,FreeSlot,NearSlot,Blocked,Interrupted,Hull,MissingHull,CountCases };

template<class Client> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):96;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        trial.ids[0]=1037;trial.ids[1]=1038;
        Map map(i);map.count=2;
        auto which=Scenario((i+i/CountCases)%CountCases);
        map.start[1]=which==NearSlot?Point(map.start[0].x+2,map.start[0].z):map.goal[0];
        Client world(trial,map,map.start[1],Normal,3.f,true);
        world.Prepare(which,i%4,1.f+.25f*(i%9));
        bool done=false;
        for (U frame=0;frame<1536;++frame) {
            std::printf("%u.%u ",i,frame);
            world.Inspect(which);
            if (!world.Tick(frame)) { done=true;break; }
        }
        Check(done);
        world.Finish();
        Show(world.Loaded());
        world.End();
    }
    return 0;
}
} // namespace simlandload
