#pragma once
#include "../include/gpg/Geometry.h"
#include "../include/gpg/Rect.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace placement {
using U=std::uint32_t;
using gpg::Rect2i;
using gpg::Rect2f;
using gpg::Vector3;
constexpr int dim=16;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float x) {
    U w;
    std::memcpy(&w,&x,4);
    return w;
}
inline void Word(U w) { std::printf("%08x ",w); }
inline void Point(Vector3 v) { Word(Bits(v.x)); Word(Bits(v.y)); Word(Bits(v.z)); }
struct Footprint {
    std::uint8_t sx,sz,layers,flags;
    float slope,minimum,maximum;
};
struct Pos { std::int16_t x,z; };
struct Center { float x,z; };
struct Site { Vector3 position; int layers; };
struct Contact { float time,reserved; int kind; };

struct Sample {
    U seed;
    U Next() { seed=seed*1664525u+1013904223u; return seed>>8; }
    Footprint primary,alternate;
    Pos cell;
    Center center;
    Rect2f bounds,overrideArea;
    float variation,water,skirt[4];
    int mobile,restriction,layers;
    bool active,allowWater,noMass;
    int blockX,blockZ;
    std::uint16_t heights[(dim+1)*(dim+1)];
    Vector3 start,direction;
    explicit Sample(U i) : seed(i*0x7a805a31u) {
        const int x=i%5==0 ? int(Next()%22)-3 : 4+int(Next()%6);
        const int z=i%7==0 ? int(Next()%22)-3 : 4+int(Next()%6);
        cell={std::int16_t(x),std::int16_t(z)};
        center={x+float(Next()%9)*.25f,z+float(Next()%9)*.25f};
        auto generate=[&](Footprint& fp) {
            fp.sx=std::uint8_t(Next()%5);
            fp.sz=std::uint8_t(Next()%5);
            fp.layers=std::uint8_t(Next()%32);
            fp.flags=std::uint8_t(Next());
            fp.slope=(Next()%6)*.25f;
            fp.minimum=float(int(Next()%9)-3)*.25f;
            fp.maximum=float(Next()%9)*.25f;
        };
        generate(primary);
        generate(alternate);
        bounds={float(x)-.75f,float(z)+.125f,float(x)+float(Next()%9)-.25f,float(z)+float(Next()%10)};
        overrideArea={3.25f,4.5f,11.875f,10.25f};
        if (i%7==0) overrideArea={5,5,8,9};
        variation=float(Next()%10)*.25f;
        water=float(Next()%21)*.25f;
        active=Next()%3!=0;
        mobile=(i%4==0);
        restriction=Next()%4;
        layers=Next()%16;
        allowWater=Next()%3==1;
        noMass=Next()%2!=0;
        for (int j=0;j<4;++j) skirt[j]=j<2 ? .25f*float(int(Next()%11)-5):.25f*float(Next()%18);
        if (i%3==0) skirt[2]=skirt[3]=0;
        blockX=x+int(i%3); blockZ=z+int(i%2);
        if (i%5>1) blockX=-1;
        for (auto& y:heights) y=std::uint16_t((i%4==1 ? 0:Next()%((i%4)*48+3))+173);
        start={x+.5f,12,z+.25f};
        direction={.01f,i%2==0 ? -1.f:1.f,-.05f};
    }
};

template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Sample s(i);
        d.Begin(s);
        d.SampleAt(s);
        d.CheckRange(s);
        d.Build(s,false);
        d.Build(s,true);
        d.Trace(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace placement
