#pragma once
#include "unitlayer_fixture.h"

namespace unitwarp {
using namespace placement;
struct Input : unitlayer::Trial {
    float pose[7],offset;
    bool ferry=false;
    float previousX=0;
    U layer,tick,tag;
    bool agent,navigator,fly,repeat;
    char packet[35]{13,35,0,18};
    explicit Input(U i):Trial(i) {
        if (mobileUnit && !army) army=1; // SetDestination queries the owning army.
        auto value=[&] { return float(int(Next()%129)-64)*.03125f; };
        for (int j=0;j<4;++j) pose[j]=i%4 ? value() : float(j==0);
        pose[4]=center.x;pose[5]=value()*70;pose[6]=center.z;
        std::memcpy(packet+7,pose,28);
        offset=i%11 ? value():0;
        layer=1u<<(i%5);
        tick=Next();tag=Next();
        agent=i%4!=2;navigator=(i%7)<4;fly=i%3==0;repeat=(i%4)==1;
    }
};
inline void Raw(const void* p,U n) {
    for (U j=0;j<n;++j) {
        U x;
        std::memcpy(&x,static_cast<const char*>(p)+j*4,4);
        std::printf("%x,",x);
    }
}
inline void Plane(U n) { std::printf("P%u,",n); }
inline void Abort(bool x) { std::printf("A%u,",U(x)); }
template<class Engine> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    Engine e;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        Input sample(i);
        e.Test(sample);
        sample.ferry=true;
        sample.previousX=sample.pose[4]+(i%4==0?0.f:i%4==1?1.f:i%4==2?-1.f:3.f);
        e.Test(sample);
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitwarp
