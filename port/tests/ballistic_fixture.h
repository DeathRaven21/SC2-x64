#pragma once
#include "mapplacement_fixture.h"
#include "physbody_fixture.h"
#include <algorithm>
#include <limits>

namespace ballistic {
using namespace placement;
using physbody::Dump;
constexpr const char* script=R"lua(
result=''
actor={
 OnImpact=function(self,value)
   if self~=actor then result=result..'!' end
   result=result..'I'..tostring(value)
 end,
 OnMotionStateChange=function(self,next,old) result=result..'S'..next..old end,
 OnLayerChange=function(self,next,old) result=result..'L'..next..old end
}
)lua";
struct Pose { float w,x,y,z;Vector3 p; };
struct Trial : Sample {
    Pose pose;
    Vector3 velocity,previous,bodyVelocity,angular,impulse,gravity;
    float gravityOverride;
    float params[10]{5.5f,8.f,2.f,1.2f,1.75f,2.25f,3.f,.0625f,.75f,-.125f};
    U layer,movement;
    bool dead,agent,alt,prevent,outside,blocked;
    explicit Trial(U i) : Sample(i+31027) {
        auto val=[&](){return (int(Next()%129)-64)*.015625f;};
        layer=i%4==0 ? 4:i%4==1 ? 8:16;
        movement=(i/4)%5==0 ? 6:(i/4)%5==1 ? 8:layer==16 ? 2:3;
        dead=i%7<3;agent=i%11<5;alt=i%13<4;prevent=i%17==5;
        outside=i%17==6;blocked=i%19==7;
        primary={1,1,15,0,20,-100,100};alternate={2,2,2,0,20,-100,100};
        blockX=blockZ=-1;
        for (auto& y:heights) y=U(256+(i%3 ? 0:Next()%32));
        active=layer!=16 || i%9<6;
        water=layer==16 ? 3.5f:12;
        float y=2.f+Next()%257*.0078125f;
        if (i%5==2) y=2.f;
        if (i%5==3) y=8.f;
        Vector3 p{7.5f+val(),y,7.5f+val()};
        pose={1,0,0,0,p};
        switch (i%7+(i/7)%4) {
        case 1:case 6: pose={.5f,.5f,.5f,.5f,p};break;
        case 2:case 4: pose={.923879504f,.382683426f,0,0,p};break;
        case 5:case 7: pose={.70710677f,0,.70710677f,0,p};break;
        case 8: pose={.9486833f,0,0,.31622776f,p};break;
        }
        velocity={val(),-1.5f+val()*1.75f,val()};
        if (i%23==5) velocity={0,-.25f,0};
        if (i%23==7) velocity={};
        previous=p-velocity;
        bodyVelocity={val(),-5.f+8*val(),val()};
        angular={val(),val(),val()};
        if (i%6<3) angular={};
        if (i%51==7) angular={-0.f,0,0};
        impulse=i%5 ? Vector3{val(),val(),val()}:Vector3{};
        gravity={0,-4.9f,0};
        if (i%9==2) gravity={val(),-9.8f,val()};
        gravityOverride=i%8<2 ? -val()*9.5f:std::numeric_limits<float>::max();
    }
};
inline void Death(const char* reason,float damage) {
    Check(!*reason && !damage);
    std::printf(" kill");
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    Driver d;
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u",i);
        d.Run(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace ballistic
