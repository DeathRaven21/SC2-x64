#pragma once
#include "pathstop_fixture.h"
#include <cstring>

namespace pathtravel {
using namespace pathturn;
using pathstop::Dump;
struct Footprint { std::uint8_t x,z,caps,flags;float slope,shallow,deep; };
struct Resume { Vector3 p,heading,v;int state; };
struct Sample : Input {
    U movement,type;
    bool wet,restart,dead,chain;
    Vector3 velocity;
    float offset,backup;
    Footprint footprint{};
    Resume resume;
    Sample(U i,floats::Random& rng):Input(i,rng) {
        movement=1+(i/3)%9;
        dead=i%107==85;
        chain=i%11==7;
        type=i%3;
        wet=(i/27)%2;
        restart=(i/9)%4!=3 && !chain;
        speedScale=.7f+speedScale*.3f;
        accScale=.5f+accScale*.5f;
        turnScale=.35f+turnScale*.65f;
        if (i%7==3 || i%17==5) radius=turnRate+9;
        if (i%8==4) goal=from+Vector3{.02f,.6f,.01f};
        if (i%8==5) goal=from+Vector3{52,.5f,15};
        float speed=.01f*(rng.Next()%75);
        if (i%7==3) speed=0;
        if (i&4) speed=-speed;
        velocity={speed,0,speed*.25f};
        if (i%5==3) velocity.y=.04f;
        if (i%9==4) {
            rotation[0]=.7f;rotation[1]=.1f;rotation[2]=.5f;rotation[3]=.5f;
        }
        if (i%37==14) {
            rotation[0]=rotation[1]=.70710677f;
            rotation[2]=rotation[3]=0;
        }
        if (i%37==18) {
            from={4,2,13};
            goal={1,2,20};
            velocity={-.7f,0,-.25f};
        }
        offset=i%5 ? -1.3f:-.1f;
        backup=i%4==2 ? 12.f:-1.f;
        footprint={std::uint8_t(1+i%4),std::uint8_t(1+i%3),std::uint8_t(i%7==6 ? 1:15),
                   0,30.f,-50.f,50.f};
        int previous=int(i%9);
        if (previous==2 || previous==5 || previous==6) maxReverse=maxSpeed*.4f;
        resume={from+Vector3{.2f,0,.2f},{0,0,1},velocity,previous};
    }
    template<class Path> void Set(Path& p) const {
        p.mUnknown240=0x1234;
        if (chain) return;
        static_assert(sizeof(p.mContinue)==sizeof(resume));
        std::memcpy(&p.mContinue,&resume,sizeof(resume));
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    pathstop::Heights(d.terrain);
    floats::Random rng{0x66ee10};
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Sample s(i,rng);
        d.Travel(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pathtravel