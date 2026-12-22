#pragma once
#include "meshlods_fixture.h"

namespace meshactor {
using namespace scmtest;
using meshlods::Paths;
using meshlods::GenerateModel;
using meshlods::Index;
using floats::Bits;

struct Sample {
    U levels=1+trial%4;
    bool castShadow=(trial&1)!=0;
    float dissolve=trial%11 ? 20 : 5.75f;
    float Cutoff(U level) const {
        return (trial%5 && level+1==levels)?float(55+trial%342):float(level)*.125f-3;
    }
};
struct Request {
    U tick,color,secondary;
    float scale[3];
    bool animated;
    explicit Request(U i)
        :tick(7*trial+i+1),color(0xff093183u+trial+i),secondary(0x30eaa81du-trial-i),
         scale{float(1+(trial+i)%51)/8.f,float(2+i)*.25f,float(1+i%3)},
         animated((i%3==1)==bool(trial&4)) {}
};
inline void Trace(U tick,U color,U secondary,const void* scale,bool shadow,bool animated,
                  bool dirty,U bones,U poseScale,U order,const void* uv) {
    std::printf("%u:%08x,%08x,%u%u%u,%u,%08x,%08x ",tick,color,secondary,
                U(shadow),U(animated),U(dirty),bones,poseScale,order);
    Words(scale,12);
    Words(uv,28);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u ",trial);
        Driver d;
        d.Test(Sample{});
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace meshactor
