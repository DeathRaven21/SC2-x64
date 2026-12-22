#pragma once
#include "econ_label_font.h"

namespace mauitest {
struct Label {
    U i;
    float x,y,z,dx,dy,dz,duration,velocity;
    U color,point;
    std::string text;
    bool HasFrames() const { return i%17!=0; }
    bool HasRoot() const { return i%17!=1; }
    explicit Label(U index)
        : i(index),x(40+i*.23f),y(float(i%19)),z(89-i*.067f),
          dx(float(int(i%13)-7)),dy(float(i%7)*.125f),dz(float(i%9)*-.75f),
          duration(i%13==0?0:i%11==0?-3.f:.25f*float(1+i%24)),
          velocity(float(int(i%137)-99)),color(0x7f228833u^i*33719),point(i%12+10) {
        if (i%5==0) text="a very long label "+std::to_string(i);
        else if (i%5!=1) text=(i&1?"+":"-")+std::to_string(i);
    }
};
template<class Host> int LabelCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Host host;
        Label v(i);
        std::printf("%x:",i);
        host.Begin(v);
        host.Add(v);
        if (v.HasFrames() && v.HasRoot()) {
            host.Step(.1875f);
            if (i&2) host.Add(Label{i+20});
            host.Step(.3125f);
        }
        host.End();
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
