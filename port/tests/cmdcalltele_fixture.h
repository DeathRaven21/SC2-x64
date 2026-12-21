#pragma once
#include "cmdteleport_fixture.h"

namespace cmdcalltele {
using cmdteleport::Trial;
using cmdteleport::U;
using cmdteleport::Bits;
using cmdteleport::Check;
using cmdteleport::Show;
struct Scene : Trial {
    U kind;
    bool mobile,loading,otherCommand,valid,idle,empty;
    float distance,radius;
    explicit Scene(U i) : Trial(i),kind(i%27),mobile(flags&1),loading((flags&6)!=0),
        otherCommand(flags&16),valid(kind!=2),idle(kind!=8),empty(kind==7),
        distance(float((i%11)+1)),radius(float(int((flags>>12)%7)-2)) {
        nav=motion=immobile=group=false;
        path=kind==3?7:1;
        mode=0;
        if (kind==3 || kind==4 || kind==5) mobile=true;
        if (kind==4) loading=false;
        if (kind==5) otherCommand=true;
        if (kind>=8 && kind<=16) { mobile=false;distance=2; }
        if (kind==17) { mobile=true;loading=true;otherCommand=false; }
        if (kind==18) { mobile=false;distance=10; }
    }
};
struct Events {
    bool idle=false,empty=false,negativeZero=false;
    void Setup(const Scene& d) { idle=d.idle;empty=d.empty;negativeZero=d.kind==10; }
    void Point(float& x,float& y,float& z) {
        Show(0xbc);
        x=empty?0.f:negativeZero?-0.f:10.75f;
        y=empty||negativeZero?0.f:3.5f;
        z=empty||negativeZero?0.f:11.25f;
    }
};
inline void Angle(double c) {
    U words[2];std::memcpy(words,&c,8);
    Show(words[0]);Show(words[1]);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    Driver driver;
    for (U i=0;i<count;++i) {
        Scene d(i);
        Show(i);
        driver.Begin(d);
        if (driver.Create(d)) {
            if (d.kind==14) driver.Unknown();
            for (U k=0;k<20;++k) {
                int state=driver.State();
                if (state==2 && d.kind==11) break;
                if (state==3 && d.kind==12) driver.Kill();
                if (state==3 && d.kind==13) driver.events.empty=true;
                if (state==3 && d.kind==15) driver.KillPassenger();
                int delay=driver.Step();
                if (delay<0 || driver.Child()) break;
                if (state==0 && delay==10) break;
                if (state==3 && delay==10) driver.events.idle=true;
                if (delay) driver.Advance(delay);
            }
            driver.Drop();
        }
        driver.End(d);
    }
    return 0;
}
} // namespace cmdcalltele
