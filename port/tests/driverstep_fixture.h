#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace driverstep {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline std::int64_t ticks=0;
inline constexpr char init[]="probe=setmetatable({},{__mode='v'})";
inline constexpr char pressure[]="probe[1]={string.rep('x',262144)}";
inline constexpr char verify[]="assert(probe[1]==nil)";

struct Script {
    U trial=0,step=0;
    unsigned Frequency() const { return 1u<<(8+trial%4); }
    float TickDuration() const { return trial%5 ? 1.f/Frequency():0.001f; }
    bool Paused() const { return (trial+step)%17==4; }
    bool Stopped() const { return (trial+step)%11==5; }
    bool Pressure() const { return step==7; }
    U Work() const {
        const U costs[]{0,1,3,7,9,10,11,25,50,99,100,101,499,500,501,999,1000,1001,
                         127,128,129,255,256,257,511,512,513,1023,1024,1025,2047,2048,2049};
        return costs[(trial+step)%33];
    }
    int Delay() const { return (trial+step)%7==0 ? 3:0; }
    void Dispatch(U beat) {
        Check(beat==step+1);
        std::printf(" D%u",beat);
        ticks+=Work();
    }
    void Wait(U ms) {
        Check(ms==unsigned(Delay()) && ms);
        std::printf(" W%u",ms);
        ticks+=ms;
    }
    void Speed(int limit) { std::printf(" L%d",limit); }
    void Trace(U first,U next,float maximum,U over100,U over500,U over1000,int limit,U value) {
        std::printf(" %u/%u/%08x/%u/%u/%u/%d/%08x",first,next,floats::Bits(maximum),
                    over100,over500,over1000,limit,value);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random rng{0x72b23c1};
    for (U i=0;i<n;++i) {
        Driver d;
        d.trial=i;
        ticks=2000;
        std::printf("%u",i);
        for (U base:{0u,1u,1023u,1024u,1025u,0x55555555u,0x80000000u,rng.Next()}) {
            for (U request:{base*3-1,base*3,base*3+1,rng.Next()}) {
                for (float factor:{1.5f,3.f,2.75f})
                    std::putchar(d.Limit(request,base,factor)?'1':'0');
            }
        }
        d.Begin();
        d.Status();
        for (d.step=0;d.step<36;++d.step) {
            d.Advance();
            d.Status();
        }
        std::puts("");
    }
    return 0;
}
} // namespace driverstep
