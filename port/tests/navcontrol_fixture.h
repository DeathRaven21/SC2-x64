#pragma once
#include "destination_fixture.h"

namespace navcontrol {
using placement::Vector3;
using placement::U;
using placement::Bits;
using placement::Check;
using destination::Raw;
inline void Log(U v) { std::printf("%x ",v); }
struct Frame : destination::Trial {
    unsigned index,op,state,status;
    bool air,group,alt,mu,through,different;
    gpg::Rect2i area;
    float acceleration;
    U placement,groupFlags;
    Frame(U i):Trial(i) {
        index=i;op=i%16;air=(i/16)%3!=1;
        status=Next()%3;state=Next()%8;
        group=Next()%5==3;alt=Next()%2;mu=Next()%3==2;
        through=Next()%2;different=Next()%5==2;
        acceleration=float(Next()%12)+.125f;
        placement=Next()%4;groupFlags=Next()%4;
        int x=Next()%8,z=Next()%8;
        area={x,z,x+int(1+Next()%5),z+int(1+Next()%5)};
        if (i%23==0) area.x1=area.x0;
        if (i%7==3) {area.x1=x+1;area.y1=z+1;}
        if (i%13==2) point=old;
        else {
            point.x=float(Next()%64)*.25f;
            point.z=float(Next()%64)*.25f;
        }
    }
};

template<class Engine,class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    Engine e;
    for (U i=0;i<n;++i) {
        Frame d(i);
        std::printf("%u ",i);
        Driver t(e,d);
        t.Snapshot();
        t.Run(d);
        t.Snapshot();
        std::putchar('\n');
    }
    return 0;
}
} // namespace navcontrol
