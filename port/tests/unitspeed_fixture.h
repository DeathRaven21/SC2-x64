#pragma once
#include "float_fixture.h"

namespace unitspeed {
using U=std::uint32_t;
using floats::Bits;
struct Data {
    struct Body { float x,y,z,density; } bodies[5];
    bool motion,agent,group,flying,transport,air;
    U count,index;
    float cache,turn,top,speed,factor,scale,steer,rotate;
    explicit Data(U i) {
        floats::Random r{0x79c600u+3823*i};
        for (auto& b:bodies) {
            auto v=[&] { return float(1+r.Next()%127)/13.f; };
            b={v(),v(),v(),v()*.15f};
        }
        motion=i%13!=0;agent=i%5!=0;group=i%4!=2;flying=i%7!=1;
        transport=i%11!=3;air=i%3!=1;
        if (i%23==1) bodies[0].density=0;
        count=r.Next()%6;index=r.Next()%3;
        cache=i%6==1 ? 1.25f:-1.f;
        turn=r.Value()*.1f;top=r.Value();speed=r.Value();
        factor=r.Value()*.012f;scale=r.Value()*.001f;
        steer=r.Value()*.003f;rotate=r.Value()*.007f;
    }
};
inline void Show(U x) { std::printf("%x ",x); }
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Driver driver;
        Data d(i);
        Show(i);driver.Begin(d);
        driver.Update();driver.Mass();
        driver.Unload(false);driver.Update();driver.Mass();
        driver.Unload(true);driver.Update();driver.Mass();
        std::puts("");
    }
    return 0;
}
} // namespace unitspeed
