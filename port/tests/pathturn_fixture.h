#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace pathturn {
using U=std::uint32_t;
using gpg::Vector3;
using floats::Bits;
using floats::Print;
inline void Require(bool ok) { if (!ok) std::abort(); }

struct Input {
    Vector3 from,goal,forward;
    float rotation[4];
    float maxSpeed,maxReverse,acceleration,brake,steer,threshold,facingRate,radius,turnRate;
    float speedScale,accScale,turnScale,cap,speed,angle;
    bool rotate;
    Input(U i,floats::Random& rng) {
        auto fraction=[&] { return float(1+rng.Next()%1000)/1000; };
        auto pick=[&] { return float(int(rng.Next()%128)-64)/8; };
        auto dir=[&] { return Vector3{pick(),pick(),pick()}; };
        from={64+pick(),2+pick(),64+pick()};
        goal=i%17==0 ? from:from+dir();
        forward=i%19==0 ? Vector3{}:i%13==0 ? goal-from:dir();
        float a=pick()*.375f;
        rotation[0]=std::cos(a);rotation[1]=0;rotation[2]=std::sin(a);rotation[3]=0;
        maxSpeed=3+fraction()*9;
        maxReverse=i%4==0 ? -1.f:maxSpeed*fraction();
        acceleration=2+fraction()*10;
        brake=i%5 ? 3+fraction()*8:0;
        steer=i%7 ? 1+fraction()*3:0;
        threshold=.2f+fraction();facingRate=90+fraction()*100;
        radius=i%6 ? fraction()*20:0;turnRate=36+fraction()*100;
        speedScale=fraction()*2;accScale=fraction()*2;turnScale=fraction()*2;
        cap=i%3 ? 20:3;speed=fraction();angle=i%8 ? fraction()*3.9f:0;
        rotate=i&1;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    floats::Random rng{0x787f90};
    U count=argc>1 ? U(std::atoi(argv[1])):2048;
    for (U i=0;i<count;++i) {
        Input input(i,rng);
        std::printf("%u ",i);
        d.Run(input);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pathturn