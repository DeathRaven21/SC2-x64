#pragma once
#include "maui_host.h"

namespace mauitest {
struct Geometry {
    float x,y,width,height;
    bool joystick,update,free;
    float distance,threshold;
};
inline void View(float x,float y,float w,float h,float cx,float cy,bool pending,bool reset) {
    std::printf(" %x %x %x %x %x %x %u %u\n",Bits(x),Bits(y),Bits(w),Bits(h),
                Bits(cx),Bits(cy),pending,reset);
}
template<class Host> int LayoutCases(int argc,char** argv) {
    unsigned count=argc>1?std::atoi(argv[1]):1024;
    Host host;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        const float threshold=i&16?125.f:90.25f;
        Geometry t{float(i%99)-17.25f,float(i%11)+4.125f,640.5f+(i%17)*8,
                   400.75f+(i%23)*8,bool(i&1),bool(i&2),bool(i&4),
                   threshold+float(int(i%3)-1),threshold};
        host.Begin(bool(i&8));
        host.Apply(t);
        t.joystick=t.update=true;
        t.distance=t.threshold;
        host.Apply(t);
        switch (i%4) {
        case 0:t.x-=20;break;
        case 1:t.y+=30;break;
        case 2:t.width+=.5f;break;
        case 3:t.height-=.125f;break;
        }
        t.free=false;
        t.distance=t.threshold+10;
        host.Apply(t);
    }
    return 0;
}
} // namespace mauitest
