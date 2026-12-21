#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdint>
#include <initializer_list>

namespace weaponmelee {
using U=std::uint32_t;
using B=std::uint8_t;
using gpg::Vector3;
using floats::Print;
struct Size {
    B x,z;
};
struct Sample {
    Size main[2],alt[2];
    bool useAlt[2],motion;
    int shape;
    Vector3 from,to;
    gpg::Sphere sphere;
    float cached;
    Sample(floats::Random& random,U i) {
        for (int j=0;j<2;++j) {
            auto n=random.Next();
            main[j]={B(n%7),B((n>>3)%7)};
            alt[j]={B((n>>6)%6),B((n>>9)%6)};
            useAlt[j]=(n>>19)&1;
        }
        motion=i&1;shape=int(i/2%3);
        auto fraction=[&] { return (int(random.Next()%93)-46)*.25f; };
        from={fraction(),0,fraction()};
        auto shift=[&] { return (int(random.Next()%45)-22)*.25f; };
        to={from.x+shift(),i%25==0?1000.f:shift(),from.z+shift()};
        sphere={to,.25f*float(random.Next()%10)};
        if (i%17==0) {
            // Touching corners, touching edges and coinciding rectangles.
            main[0]=main[1]=alt[0]=alt[1]={2,2};
            from={0,0,0};to={i%3?2.f:0,0,i%5?2.f:0};
            sphere={to,i%2?.25f:1.f};
        }
        cached=i%2 ? -123.f:float(i%14);
    }
};
template<class T>
int Cases(int argc,char** argv) {
    floats::Random random{0x27fc5f};
    int n=argc>1?std::atoi(argv[1]):4096;
    T scene;
    for (int i=0;i<n;++i) {
        Sample d(random,i);
        scene.Prepare(d);
        for (bool unit:{false,true}) {
            scene.Melee(unit,d.cached);
            for (bool mode:{false,true}) scene.Test(unit,mode,d.cached);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace weaponmelee
