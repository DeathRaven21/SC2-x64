#pragma once
#include "materialize_fixture.h"

namespace materialize {
inline constexpr char giftScript[]=R"(
upgrade={}
builder.OnGiveUnitUpgrade=function(self,other)
    if self==builder then result=result..(other==upgrade and "G" or "?") end
end
upgrade.OnStopBeingBuilt=function(self,other,layer)
    if self==upgrade and other==builder then result=result.."B"..layer end
end
)";
inline constexpr const char* offered[]={"UaA0123","Other","UAA0123","raw\\Hidden.LongModuleName",""};
inline constexpr const char* received[]={"uaa0123","OTHER","other","raw/hidden.longmodulename",""};
inline void TraceCreation(const float* pose,U mode,bool flag24,bool flag25,bool flag30) {
    for (U k=0;k<7;++k) Show(Bits(pose[k]));
    Show(mode);Show(flag24+2*flag25+4*flag30);
}
template<class Driver> int GiftCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Sample sample(i);
        sample.builder=false;
        Driver d(sample);
        float pose[7]={1,0,.25f,.5f,float(i)+.5f,-11.25f,float(i%77)};
        d.Give(i,sample.layer,pose);
        d.Trace();
    }
    return 0;
}
} // namespace materialize
