#pragma once
#include "simdrive_fixture.h"

namespace simpickup {
using namespace simdrive;
constexpr auto script=R"(
result=''
carrier={}
passenger={
 OnAddToStorage=function(self,other) result=result..(other==carrier and 'S' or '?') end,
 OnMotionStateChange=function(self,to,from) result=result..to..from end,
 OnMotionHorzEventChange=function(self,to,from) result=result..to..from end
}
)";
enum Mode : U { Normal,Near,Split,Delayed,Relocate,Cancel,Ferry,Inactive,Count };
template<class World> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        Map map(i);map.count=1;
        auto mode=Mode((i+i/Count)%Count);
        auto goal=mode==Near?map.start[0]:map.goal[0];
        World world(trial,map,goal,mode,i%3?float(i%5+1):-1.f);
        bool complete=false;
        for (U frame=0;frame<512;++frame) {
            if (mode==Delayed && frame==181) world.Activate();
            if (mode==Inactive && frame==23) world.Loading(true);
            if (mode==Cancel && frame==37) world.Loading(false);
            if (mode==Relocate && frame==48) world.Place(Point(6,24));
            std::printf("%u.%u ",i,frame);
            if (!world.Tick(frame)) { complete=true;break; }
        }
        Check(complete);
        world.End();
    }
    return 0;
}
} // namespace simpickup
