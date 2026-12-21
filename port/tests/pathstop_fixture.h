#pragma once
#include "pathturn_fixture.h"

namespace pathstop {
using namespace pathturn;
struct Sample : Input {
    U movement,type;
    bool wet;
    Vector3 velocity;
    Sample(U i,floats::Random& rng):Input(i,rng) {
        movement=1+(i/2)%9;
        type=3+(i&1);
        wet=(i/18)%2;
        speedScale=.55f+speedScale*.45f;
        accScale=.5f+accScale*.5f;
        if (i%21<2) {
            acceleration=1.f;accScale=1.f;brake=0;
            speedScale=1;maxSpeed=9;cap=10;
        }
        float speed=i%21<2 ? .61f:.01f*(rng.Next()%75);
        if (i%7==3) speed=0;
        if (i&4) speed=-speed;
        velocity={speed,0,speed*.25f};
        if (i%5==3) velocity.y=.04f;
        if (i%9==4) {
            rotation[0]=.7f;rotation[1]=.1f;rotation[2]=.5f;rotation[3]=.5f;
        }
    }
};

template<class Terrain> void Heights(Terrain& t) {
    for (int z=0;z<t.Height();++z)
        for (int x=0;x<t.Width();++x)
            t.Data()[z*t.Width()+x]=std::uint16_t(830+(x*7+z*5)%517);
    t.UpdateRanges({0,0,256,256});
}
template<class Path,class Point> void Dump(const Path& p,Point* first,U count) {
    Print(p.mUnknown240);Print(p.mUnknown244);Print(p.mType);
    Print(p.mContinue);
    Print(count);
    for (U i=0;i<count;++i) Print(first[i]);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    Heights(d.terrain);
    floats::Random rng{0x66e500};
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Sample s(i,rng);
        d.Stop(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pathstop