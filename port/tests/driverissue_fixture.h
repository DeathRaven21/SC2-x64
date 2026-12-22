#pragma once
#include "client_fixture.h"
#include "float_fixture.h"

namespace driverissue {
using clients::Check;
using clients::U;
inline std::int64_t ticks;
struct Script {
    U trial=0,pass=0,waits=0;
    U Presented() const {
        const U beats[]{0,1,0x7ffffffe,0x7fffffffu,0x80000000u,0xfffffffdu,~0u};
        return beats[trial%7];
    }
    U Issued() const {
        const U ahead[]{0,1,2,3,5,8,19,20,21,98,99,100,127,~0u};
        return Presented()+ahead[(trial/3)%14];
    }
    U Partial() const {
        const U offset[]{~0u,~0u,0,1,98,99,0x80000000u};
        return Issued()+offset[(trial/5+pass/2)%7];
    }
    U Available() const {
        const U beats[]{0,0,1,2,0x80000000u,0x80000001u,~0u};
        return beats[(trial/13+pass/3)%7];
    }
    int Speed() const { return int((trial/13)%21)-10; }
    float Lag() const {
        const float choices[]{0,500,-500,0.5f,1999.875f,2000.f,20000.f};
        return choices[(trial/17)%7];
    }
    U Phase() const { return trial%9 ? 1:1+(trial/11)%4; }
    unsigned Frequency() const { return trial%3==2 ? 8192:1024; }
    U Depth() const { return trial%13 ? 0:9+trial%3; }
    bool Held() const { return trial%29==6; }
    bool Paused() const { return (trial&1)!=0; }
    int Debug() const { return int(trial%5)-1; }
    std::int64_t Epoch() const { return trial%31 ? 1000:5000; }
    std::int64_t Released() const { return 5000-Epoch(); }
    std::int64_t Pending() const { return trial%11 ? 4000:0; }
    void Begin() {
        const int offsets[]{-5,0,1,2,5,10,99,100,248,249,250,251,500,1024,1999,2000,10000};
        ticks=5000+std::int64_t(offsets[(trial/19)%17])*Frequency()/1000;
        std::printf("%u",trial);
    }
    void Poll() {
        Check(pass<32);
        if (pass++) ticks+=3;
        std::printf(" P");
    }
    bool Wait(U ms) {
        Check(ms && ms<=10);
        std::printf(" W%u",ms);
        ticks+=std::int64_t(ms)*Frequency()/1000;
        return ++waits==trial%4+1;
    }
    void Trace(U issued,std::int64_t pending,U phase,U color) {
        std::printf(" %u/%lld/%u/%08x\n",issued,(long long)pending,phase,color);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        ticks=5000;
        Driver d;
        d.trial=i;
        d.Run();
        Check(d.waits==i%4+1);
    }
    return 0;
}
} // namespace driverissue
