#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace bloomtest {
using U=unsigned;
using gpg::Vector4;
using floats::Print;
struct Case {
    U w,h,flags;
    float gain,sigma,level,spacing,multiplier;
    U count,rays,passes;
    float threshold,angle,length,tint,decay,starLevel;
    float distance,range,nearOffset,farOffset,sharpNear,sharpFar,strength,fade,base;
};
inline void Pair(U i,float x,float y) { std::printf("c%u ",i); Print(x); Print(y); }
inline void Texture(U t,U s) { std::printf("t%u.%u ",t,s); }
inline void Sampler(U s) { std::printf("s%u ",s); }
inline void Program(U id) { std::printf("p%u ",id); }
inline void Target(U id) { std::printf("r%u ",id); }
inline void Viewport(U w,U h) { std::printf("v%u.%u ",w,h); }
inline void Quad() { std::printf("q "); }
inline void Clear() { std::printf("k "); }
inline void Reset() { std::printf("z "); }

inline void Samples(const Vector4* p,U n,bool star) {
    std::printf("a%u ",n);
    // Gaussian4 consumes only the first four of the 16 reserved slots.
    // Star offsets use only xy in slots eight through fifteen.
    if (n==16 && !star) n=4;
    for (unsigned i=0;i<n;++i)
        if (star && i>=8) { Print(p[i].x); Print(p[i].y); }
        else Print(p[i]);
}

template<class Load>
void Configure(Load load) {
    load("","","");
    load("","","");
    load("SightA","","Fog");
    load("sighta","","fog");
    load("miss","SightB","");
    load("SightA","SightB","Fog");
    load("","","miss");
    load("","","");
}

template<class Test> int Run(int n) {
    floats::Random r{0xa52eb4u};
    auto f=[&](float scale) { return float(1+r.Next()%511)*scale; };
    for (int j=0;j<n;++j) {
        U i=unsigned(j);
        Case c{};
        c.w=15+r.Next()%4096;
        c.h=19+r.Next()%2160;
        c.flags=i%256;
        c.gain=f(.005f);
        c.sigma=.4f+f(.008f);
        c.level=f(.015f);
        c.spacing=f(.005f);
        c.multiplier=f(.004f);
        c.count=r.Next()%4;
        c.rays=1+r.Next()%5;
        c.passes=1+r.Next()%3;
        c.threshold=i&8?1.f:f(.001f);
        c.angle=f(.02f)-3;
        c.length=f(.006f);
        c.tint=f(.001f);
        c.decay=.75f+f(.00045f);
        c.starLevel=f(.01f);
        c.distance=f(.3f);
        c.range=10+f(4);
        c.nearOffset=f(.25f);
        c.farOffset=c.nearOffset+60+f(2);
        c.sharpNear=f(.1f);
        c.sharpFar=c.sharpNear+25+f(.5f);
        c.strength=f(.01f);
        c.fade=f(.004f);
        c.base=f(.002f);
        if (!(i%127)) {
            c.w=1280; c.h=720;
            c.flags=0xfd;
            c.gain=1.4f; c.sigma=1.8f; c.level=c.spacing=c.multiplier=1;
            c.count=1;
        }
        std::printf("%u ",i);
        Test{}.Step(c);
        std::puts("");
    }
    return 0;
}
} // namespace bloomtest
