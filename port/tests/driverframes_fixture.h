#pragma once
#include "client_fixture.h"

namespace driverframes {
using clients::Check;
using clients::U;
inline std::int64_t ticks;
struct Script {
    U beat=0,step=0,trial=0,sleeps=0,messages=0,idles=0;
    bool frameEvent=false,acquiring=false;
    void Start(U i) {
        trial=i;
        const U cases[]{0,1,48,49,50,98,99,100,0xfffffffeu,0xffffffffu};
        beat=cases[i%10];
        ticks=3000+int(i)*73;
    }
    std::int64_t Epoch() const { return trial%3 ? -203:6501; }
    int Focus() const { return int((trial+step)%6)-1; }
    bool Flag() const { return (trial+step)%3==0; }
    int PausedBy() const { return (trial+step)%4 ? -1:int(trial%4); }
    bool Stopped() const { return (trial+step)%7==3; }
    U Cost() const { return 1+(trial+step)%5; }
    void Wake() { std::printf(" W"); }
    void Event(bool active) {
        if (!active) Check(frameEvent);
        frameEvent=active;
        std::printf(active?" F":" R");
    }
    void Poll() {
        std::printf(" P");
        idles=0;
        messages=(trial+sleeps)%3;
    }
    bool Pending() {
        std::printf("?");
        return messages>0;
    }
    void Dispatch() {
        Check(messages>0);
        --messages;
        std::printf("D");
    }
    bool Idle() {
        std::printf("I");
        if (!idles && trial%2) ++messages;
        return ++idles<1+trial%4;
    }
    bool Sleep(U ms) {
        Check(ms==100 && sleeps);
        std::printf("S");
        ticks+=7;
        return !--sleeps;
    }
    void Received(U b,U focus,int pause,bool stopped) {
        std::printf(" [%u/%d/%d/%u]",b,int(focus),pause,unsigned(stopped));
    }
    void State(U presented,std::int64_t release,bool ready,U sync) {
        Check(ready==frameEvent);
        std::printf(" %u/%lld/%u/%08x",presented,(long long)release,unsigned(ready),sync);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver d;
        d.Start(i);
        std::printf("%u",i);
        d.Begin();
        d.Eject();
        d.Eject();
        d.sleeps=1+i%2;
        d.acquiring=true;
        d.Acquire();
        Check(!d.sleeps);
        d.acquiring=false;
        d.Trace();
        U count=1+i%8;
        for (U j=0;j<count;++j) {
            ++ticks;
            d.Push();
            d.Trace();
        }
        d.CheckSynchronous();
        for (U j=0;j<count;++j) {
            ticks+=2;
            d.Take(j&1);
            d.Trace();
        }
        d.sleeps=1+i%3;
        d.Take(false);
        Check(!d.sleeps);
        d.Trace();
        for (U j=0;j<i%4;++j) d.Push();
        d.Stop();
        std::printf("\n");
    }
    return 0;
}
} // namespace driverframes
