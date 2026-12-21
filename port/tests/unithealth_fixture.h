#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <limits>

namespace unithealth {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr char script[]=R"(
result=""
probe=0
actor={
  OnHealthChanged=function(self,next,old)
    if self~=actor then error("owner") end
    result=result.."["..next..","..old.."]"
    probe=probe+1
    if probe==1 then error("health probe") end
    if probe==2 then error({}) end
    if probe==3 then return 7,self end
  end
}
)";
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    Driver d;
    d.Begin(0,100,0);
    d.Pad();
    for (float value:{25.f,50.f,100.f}) d.Apply(0,value);
    d.Unpad();
    d.End();
    for (U i=0;i<n;++i) {
        floats::Random r{0x75fe00u+833*i};
        float cap=i%9==1 ? 100.f:i%29==0 ? 0:float(1+r.Next()%500)*.125f;
        float hp=(int(r.Next()%13)-1)*.125f*cap;
        std::printf("%u",i);
        d.Begin(hp,cap,i);
        for (U k=0;k<10;++k) {
            float value=(int(r.Next()%23)-11)*.125f*cap;
            if (k==0) value=hp;
            if (k==1) value=cap*.5f;
            if (k==2) value=-cap*.25f;
            if (k==3) value=0;
            if (k==4) value=cap;
            if (k==5) value=-.01f;
            if (k==6) value=.01f;
            if (k==7 && i%17==1) value=std::numeric_limits<float>::infinity();
            if (k==8 && i%11==3) value=floats::FromBits(0x7fc00003);
            d.Apply(k<=1 ? 0:k==6 || k==8 ? 1:2,value);
        }
        d.End();
    }
    return 0;
}
} // namespace unithealth
