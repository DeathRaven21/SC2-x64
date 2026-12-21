#pragma once
#include "simdrive_fixture.h"

namespace simorder {
using namespace simdrive;
constexpr U unitId=1037;
constexpr const char* script=R"lua(
result=''
function log(self,next,old)
  if self~=actor then result=result..'bad' end
  result=result..'['..tostring(next)..','..tostring(old)..']'
end
actor={OnMotionHorzEventChange=log,OnMotionVertEventChange=log,
       OnMotionTurnEventChange=log,OnMotionStateChange=log,OnHealthChanged=log,OnStunned=log}
)lua";
enum Mode : U {
    Direct,Waypoint,Append,Replace,Stop,Duplicate,Restart,WrongSender,
    Unauthorized,NoMove,OffMap,DuplicateId,OverrideQueue,Retarget,Cancel,Chain,ModeCount
};
inline void Replay(const char* bytes,U n) {
    std::putchar('[');
    for (U i=0;i<n;++i) std::printf("%02x",static_cast<unsigned char>(bytes[i]));
    std::putchar(']');
}
template<class World> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=trial.beat=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        trial.ids[0]=unitId;
        Map map(i);
        map.count=1;
        U sender=1+i%8,id=(sender<<24)+i*4+23;
        Mode mode=Mode((i+i/ModeCount)%ModeCount);
        World world(trial,map,sender,mode);
        Cell goal=map.goal[0],other=Point(5+i%9,22+i%8);
        bool rejected=mode==Unauthorized || mode==NoMove || mode==OffMap || mode==WrongSender;
        world.Order(mode==WrongSender ? id^0x1000000:id,mode==OffMap ? Cell{46,4}:goal,true);
        if (mode==Waypoint || mode==Chain || mode==OverrideQueue) world.Order(id+1,other,false);
        if (mode==Chain) world.Order(id+2,Point(8,9),false);
        U edit=7+(i/16)%16;
        for (U frame=1;frame<=660;++frame) {
            // A route may keep pushing against a blocked cell after a waypoint.
            if (frame==640) world.Order(id+3,{0,0},true,true);
            if (frame==edit) {
                switch (mode) {
                case Append: world.Order(id+1,other,false);break;
                case Replace: world.Order(id+1,other,true);break;
                case Restart: case Stop: world.Order(id+1,{0,0},true,true);break;
                case Duplicate: world.Order(id+1,goal,true);break;
                case DuplicateId: world.Order(id,other,true);break;
                case OverrideQueue: world.Order(id+2,Point(12,15),true);break;
                case Retarget: world.Edit(id,other,false);break;
                case Cancel: world.Edit(id,other,true);break;
                default: break;
                }
            }
            if (mode==Restart && frame==edit+5) world.Order(id+2,other,true);
            std::printf("%u.%u ",i,frame);
            bool running=world.Tick(frame,id);
            std::putchar('\n');
            if (frame==1) Check(running!=rejected);
            if (!running && (mode!=Restart || frame>edit+5)) break;
            Check(frame<660);
        }
        world.Finish(id);
        std::putchar('\n');
    }
    return 0;
}
} // namespace simorder
