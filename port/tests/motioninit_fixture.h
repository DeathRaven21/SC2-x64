#pragma once
#include "mapplacement_fixture.h"

namespace motioninit {
using placement::U;
using placement::Check;
using placement::Bits;
constexpr auto script=R"lua(
result=''
actor={OnMotionVertEventChange=function(self,next,old)
  result=result..(self==actor and 'V' or '!')..next..old
end}
)lua";

struct Trial : placement::Sample {
    float dimensions[11],pose[7],offset,range,fuel;
    U layer;
    bool air,pod,existing;
    explicit Trial(U i):Sample(i) {
        auto signedValue=[&](){ return float(int(Next()%1201)-600)/701.f; };
        for (float& f:dimensions) f=.01f+float(Next()%900)/71.f;
        for (int k=8;k<11;++k) dimensions[k]=signedValue();
        if (i%31==0) dimensions[1]=0;
        if (i%11==0) dimensions[6]=0;
        for (auto& f:pose) f=signedValue();
        pose[4]=center.x;pose[5]=signedValue()*10;pose[6]=center.z;
        range=i%7 ? signedValue()*5 : 0;offset=signedValue()*4;
        fuel=i%3?signedValue()*100:0;
        layer=i%23 ? 1u<<(i%5) : 0;
        air=layer==16 || (i%4==1);pod=(i/3)&1;existing=i&1;
    }
};
inline void Show(U v) { std::printf("%x,",v); }
inline void Raw(const void* data,U n) {
    for (U i=0;i<n;++i) {
        U v;
        std::memcpy(&v,static_cast<const char*>(data)+4*i,4);
        Show(v);
    }
}
template<class Engine> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    Engine run;
    for (U i=0;i<count;++i) run.Test(Trial(i));
    return 0;
}
} // namespace motioninit
