#pragma once
#include "float_fixture.h"
#include <cmath>
#include <initializer_list>

namespace simtime {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Meta(const char* name,const char* group,const char* help,float value) {
    std::printf("%s [%s] [%s] %08x\n",name,group,help,floats::Bits(value));
}
constexpr char script[]="assert(SecondsPerTick()==0.1 and SecondsPerTick('ignored')*10==1)";

template<class Test> int Run(int argc,char** argv) {
    Test::Lua();
    for (int i=-64;i<=64;++i) {
        float rate=Test::Multiplier(i);
        std::printf("%d %08x",i,floats::Bits(rate));
        for (float v:{std::nextafter(rate,0.f),rate,std::nextafter(rate,INFINITY)})
            std::printf(" %d",Test::Speed(v));
        std::putchar('\n');
    }
    for (U bits:{0u,0x80000000u,1u,0x7f800000u,0xff800000u,0xffc00000u,0x7faa1234u})
        std::printf("%08x %d\n",bits,Test::Speed(floats::FromBits(bits)));
    floats::Random random{0x6129d0};
    int n=argc>1 ? std::atoi(argv[1]) : 4096;
    for (int i=0;i<n;++i) {
        float value=i&1 ? random.Finite() : float(random.Next()%1100000)*.00001f;
        std::printf("%08x %d\n",floats::Bits(value),Test::Speed(value));
    }
    return 0;
}
} // namespace simtime
