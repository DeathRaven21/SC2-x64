#pragma once
#include "gameapplicationstats_fixture.h"
#include <array>
#include <cstring>

namespace appframe {
using appstats::U;
using appstats::trial;
using appstats::Check;
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline U seed;
inline U ticks;
inline std::int64_t Now() { return (std::int64_t(13)<<32)+(++ticks*17); }
inline bool Recording() { return (seed&15)<3; }
inline float Rate() { return (seed&0x10)?60.f:24.f; }
inline float Minimum() { return (seed&0x20)?10.f:16.75f; }
inline bool Input() { return seed&0x40; }
inline bool Player() { return seed&0x80; }
inline bool Driver() { return Player() || (seed&0x100); }
inline bool UI() { return seed&0x200; }
inline bool Hidden() { return seed&0x400; }
inline bool Continue() { return (seed&0x1800)!=0; }
inline bool Sample() { return seed&0x2000; }
inline bool HasHeap() { return seed&0x4000; }
inline float Delay() { return float(int(seed%5)-2)*.0125f; }
inline int Tick() { return (trial*317)%1973; }
inline float Fraction() { return (seed%113)/114.f; }
inline double Elapsed() {
    static constexpr double ms[]{0,.125,1,9.75,10,11.25,16,16.75,17,20,39.5,2999,3000,3001,4000};
    return ms[(trial+seed)%15];
}
inline std::array<U,5> Totals() {
    if (!HasHeap()) return {};
    return {seed,seed*741,trial*23970,seed*373,seed^0x88301da9u};
}
inline void Trace(char key) { std::printf(" %c",key); }
inline void Seconds(char key,float time) { std::printf(" %c%x",key,Bits(time)); }
inline void Flag(char key,bool flag) { std::printf(" %c%d",key,int(flag)); }
inline void Wake(float ms) { Seconds('W',ms); }
inline bool World(float seconds) { Seconds('w',seconds);return Continue(); }
inline void Cameras(float fraction,float seconds) { Seconds('c',fraction);Seconds('C',seconds); }
inline void Log(const char* fmt,const char* state) { std::printf(" %s=%s",fmt,state); }
inline void State(bool commands,bool minimized,bool initial,U last,U high,U count,U median,
                  int tick,U fraction,U seconds) {
    std::printf(" |%d%d%d %x.%x %u %u %x %d %x %x",int(commands),int(minimized),int(initial),
                high,last,ticks,count,median,tick,fraction,seconds);
}
template<class T> int Run(int argc,char** argv) {
    T target;
    constexpr const char* rates[]{"", "0", "30", "-2.5", "59.94", "bad", "", "1.125"};
    U count=argc>1?U(std::atoi(argv[1])):4096;
    bool sampled=false;
    for (trial=0;trial<count;++trial) {
        seed=(trial+16)*1437265031u;
        if (!(trial%32)) {
            const char* rate=rates[(trial/32)%8];
            const char* args[]{"test","/FRAMERATE",rate};
            target.Begin(*rate?3:1,args);
        }
        std::printf("%u",trial);
        target.Frame();
        if (Sample() && Elapsed()>3000) sampled=true;
        for (U i=sampled?0:5;i<11;++i) target.Dump(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace appframe
