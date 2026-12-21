#pragma once
#include "projlaunch_fixture.h"

namespace projlaunch {
struct Guidance {
    float pose[7],goal[3],axis[3],spin[3],rate,max,seconds,extent;
    U next,kind;
    bool lead,underwater,stay,align,tracking,ground,alternate;
    explicit Guidance(const Sample& s) {
        U i=s.index;
        const float rotations[][4]={{1,0,0,0},{0,0,1,0},{0,1,0,0},{.5f,.5f,.5f,.5f},
            {.70710677f,-.70710677f,0,0},{.8f,0,.6f,0},{.8f,.6f,0,0}};
        std::memcpy(pose,s.pose,sizeof pose);
        if (i%8!=7) std::memcpy(pose,rotations[i%8],16);
        std::memcpy(goal,s.goal,12);
        if (i%19==0) std::memcpy(goal,pose+4,12);
        if (i%41==0) {pose[0]=1;pose[1]=pose[2]=pose[3]=0;std::memcpy(goal,pose+4,12);goal[2]-=1;}
        for (U k=0;k<3;++k) {
            axis[k]=i%17 ? s.gravity[k]:0.f;
            spin[k]=s.attrs[2*k+2];
        }
        rate=i%23?float(i%3000):0;
        max=i%5 ? float(i%17)+.25f : 0;
        seconds=i%13 ? float(i%19)*.0625f : 0;
        extent=i%3 ? float(i%24)*.625f : 0;
        next=s.tick+U(i%9==2);
        kind=i%6<2 ? 0 : (i%6<4 ? 1 : 2);
        lead=s.flags[11];underwater=s.flags[4];stay=s.flags[12];align=s.flags[9];
        tracking=s.flags[6];ground=s.flags[7];alternate=s.flags[5];
    }
};
inline constexpr char callbacks[]=R"(
result=''
projectile={OnLostTarget=function(self) result='lost' end}
)";
} // namespace projlaunch