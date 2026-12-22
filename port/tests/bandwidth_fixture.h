#pragma once
#include "float_fixture.h"
#include <cstdint>

namespace bandwidth {
using U=uint32_t;
using floats::Print;
inline int64_t now=0x100000000;
inline constexpr int64_t frequency=1000000;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i;
    int x=i%19==7?-37:int(i%51)-2,y=i%11==6?-60:int(i%57)+12;
    int width=i%17==4?25+int((i%37+7)/8):33+int(i%17),height=43+int(i%50);
    bool driver=i%29!=2,manager=i%31!=4,live=i%23!=1;
    float ascent=6.f+.25f*float(i%5),descent=1.f+.25f*float(i%7);
    float measure=22.f+.125f*float(i%37);
    float seconds=1.5f+float(i%19)*.12345f;
    float kernel=.125f+float(i%13)*.091234f;
    U Count(U channel) const { return i%9==0?0:1+(i*41+channel*13)%43; }
    uint64_t End(U channel) const { return uint64_t(now)*2+channel*7777777; }
    template<class Emit> void Stats(U channel,int ms,Emit emit) const {
        Print(channel); Print(ms);
        const auto n=Count(channel);
        auto start=End(channel)-ms*1000;
        for (U j=0;j<n;++j) {
            int bytes=1+int((j*53+i*71+channel*41)%1897);
            if (i%13==4) bytes*=300;
            if (i%11==0) bytes=1;
            emit((j*7+i)%3==1,start+uint64_t(j)*ms*1000/n,bytes);
        }
    }
};
template<class Host> int Run(int argc,char** argv) {
    Host host;
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        now+=i%5==2?1000000:i%7==3?999999:87433;
        Print(i);
        host.Draw(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace bandwidth
