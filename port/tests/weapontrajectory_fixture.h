#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdint>
#include <cstdlib>

namespace trajectory {
using U=std::uint32_t;
using V=gpg::Vector3;
struct Case {
    U i,arc;
    int bone;
    V from,previous,velocity,pending,target,delta,offset,direction;
    float w,y,min,max,height,speed,reduce,center,range,gravity,saved,randomness;
    bool motion,enabled,solution,clear,disabled;
    const char* label;
};
inline void Show(U x) { floats::Print(x); }

template<class Map,class Test> int Run(int argc,char** argv,Test test) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    Map map(16,16);
    floats::Random rng{0x7e1290};
    auto f=[&](U end) { return float(rng.Next()%end)/16; };
    for (U i=0;i<n;++i) {
        if (!(i%32)) {
            map.Fill({0,0,17,17},f(32));
            map.Fill({7,1,10,15},f(144));
        }
        Case d{};
        d.i=i;
        d.arc=i%3;
        d.from={f(64)+1,f(96)+1,f(160)+2};
        d.previous=d.from;
        if (i&1) { d.previous.x+=f(16);d.previous.y+=f(12); }
        d.target={f(64)+11,f(112),f(160)+2};
        d.pending={d.from.x+.125f,d.from.y-.25f,d.from.z};
        d.bone=i%4 ? -1:2;
        d.delta={f(32)-1,f(16)-.5f,f(16)-.5f};
        d.motion=i%7<3;
        d.velocity={f(16)-.5f,f(8)-.25f,f(16)-.5f};
        d.offset={f(8),f(32),f(8)};
        d.direction={.25f,f(31)-.9375f,.5f};
        d.w=i&8 ? .8f:1;
        d.y=i&8 ? .6f:0;
        d.min=i%8 ? 1:12;
        d.max=i%11 ? 24:8;
        d.height=i%7 ? 10:1;
        d.speed=i%13 ? f(640)+2:0;
        d.reduce=i%5 ? f(384):0;
        d.center=f(11520)-360;
        d.range=i%4 ? f(2880):180;
        d.gravity=i%9 ? -4.9f:-f(200);
        d.saved=i%3 ? -2:f(256)*f(256);
        d.randomness=f(32);
        d.enabled=i%10!=3;
        d.solution=i%9!=4;
        d.clear=i%6<2;
        d.disabled=i%4==3;
        d.label=i&1 ? "Main":"Right secondary turret";
        if (i%23==0) {
            d.target={d.from.x+8,d.from.y+2,d.from.z};
            d.min=i&1 ? 8:0;
            d.max=8;
            d.height=2;
            d.offset={};
            d.w=1;d.y=0;
            d.center=0;d.range=90;
        }
        if (i%128>=122) {
            // Vertical fire and the adjacent float on each side of +/-1.
            constexpr U limits[]={0x3f7fffff,0xbf7fffff,0x3f800000,0xbf800000,
                                  0x3f800001,0xbf800001};
            d.direction.y=floats::FromBits(limits[i%128-122]);
            d.arc=1;
            d.enabled=d.solution=true;
            d.speed=12;d.reduce=0;
            d.min=0;d.max=24;d.height=12;
            d.target={d.from.x+6,d.from.y+.25f,d.from.z};
        }
        test(map,d);
        std::puts("");
    }
    return 0;
}
} // namespace trajectory
