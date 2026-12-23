#pragma once
#include "hudtooltip_fixture.h"

namespace hudtipplace {
using hudtooltip::U;
using hudtooltip::Check;
using hudtooltip::Bits;
struct Trial {
    U i;
    hudtooltip::Trial Base() const { return {1+i%8}; }
    int Width() const { return 360+int((i*43)%1680); }
    int Height() const { return 180+int((i*29)%900); }
    bool Hidden() const { return i%17==0; }
    bool Enabled() const { return i%19!=0; }
    bool Pending() const { return i%21!=0; }
    float Offset() const { return i%2?2.f:(int(i%53)-17)*.375f; }
    float Edge() const { return i%3?20.f:(int(i%31)-7)*2.125f; }
    std::string Name() const { return std::string(i%26+1,'A'+i%23); }
    hudtooltip::Layout Anchor() const {
        int w=int(i*7%82)+9,h=int(i*17%74)+5;
        int x[]={-47,0,3,Width()/2,Width()-w-19,Width()-w,Width()+3};
        int y[]={-21,0,24,Height()/2,Height()-55,Height()-h,Height()+13};
        int a=x[i%7],b=y[(i/7)%7];
        return {U(a),U(a+w),U(b),U(b+h)};
    }
};
inline void State(bool held,U elapsed,U windows,const char* text) {
    std::printf(" held %u %x %u [%s]",held,elapsed,windows,text);
}
template<class Run> int Cases(int argc,char** argv,Run execute) {
    U n=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        hudtooltip::trial=i;
        hudtooltip::events.clear();
        std::printf("%u",i);
        execute(Trial{i});
        std::printf(" %s\n",hudtooltip::events.c_str());
    }
    return 0;
}
} // namespace hudtipplace
