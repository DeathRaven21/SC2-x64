#pragma once
#include "simdrive_fixture.h"

namespace simload {
using namespace simdrive;
constexpr auto script=R"(
result=''
carrier={
 OnTransportUnloadUnit=function(self,unit) result=result..(unit==passenger and 'P' or '?') end,
 OnTransportOrdered=function() result=result..'O' end,
 OnStartTransportLoading=function() result=result..'L' end,
 OnStopTransportLoading=function() result=result..'E' end,
 OnTransportAborted=function() result=result..'A' end,
 OnStartTransportUnloading=function() result=result..'U' end,
 OnStopTransportUnloading=function() result=result..'D' end
}
brain={OnTransportFull=function() result=result..'F' end}
passenger={
 OnAssignedFocusEntity=function() result=result..'T' end,
 OnStartTransportBeamUp=function(self,other,bone)
   result=result..(self==passenger and other==carrier and 'B' or '?')..tostring(bone)
 end,
 OnStopTransportBeamUp=function() result=result..'X' end,
 OnRemoveFromStorage=function(self,other) result=result..(other==carrier and 'R' or '?') end,
 OnAddToStorage=function(self,other) result=result..(other==carrier and 'S' or '?') end,
 OnMotionHorzEventChange=function(self,to,from) result=result..to..from end
}
)";
enum Mode : U { Normal,Near,Split,Timeout,First,Ordered,Moving,Seabed,Count,Manual };
template<class World> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        Map map(i);
        map.count=2;
        auto mode=Mode((i+i/Count)%Count);
        map.start[1]=mode==Near?Point(map.start[0].x+1,map.start[0].z):map.goal[0];
        World world(trial,map,map.start[1],mode,i%3?float(i%5+1):-1.f);
        bool complete=false;
        for (U frame=0;frame<1536;++frame) {
            std::printf("%u.%u ",i,frame);
            if (!world.Tick(frame)) { complete=true;break; }
        }
        Check(complete);
        world.End();
    }
    return 0;
}
} // namespace simload
