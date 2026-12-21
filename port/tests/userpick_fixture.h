#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace picktest {
using U=unsigned;
using gpg::Vector3;
constexpr gpg::AxisAlignedBox bounds{{-.7f,-.4f,-1.25f},{.85f,1.5f,1.19f}};
constexpr const char* categories[]{"SELECTABLE","UNTARGETABLE","FERRYBEACON","CARRIER",
                                    "TRANSPORTATION","FACTORY","POD"};
constexpr U ids[]{0,1,0x20000002,0x100003};
struct Target {
    Vector3 p;
    float w=1,y=0,scale=1;
    U mask=1,parent=0xf0000000u;
    bool dead=false,built=false,flag=false,busy=false,visual=true;
};
struct Case {
    Target items[4]{};
    bool upgrade=false,match=false,perspective=false;
    float distance=60,lowerBound=125;
    int minimum=0;
};

template<class Test>
int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):2048;
    floats::Random rng{0x933c0aff};
    for (int i=0;i<n;++i) {
        Case c;
        c.perspective=i&1;
        if (i%4==1) c.lowerBound=47.f;
        if (i%4==2) c.lowerBound=150.f;
        if (i%4==3) c.lowerBound=124.f;
        c.distance=i%5==0 ? 150.f : (i%7==0?125.f:48.f);
        c.minimum=i%9==0?65:0;
        for (Target& t:c.items) {
            t.p={64+rng.Value()*.005f,8+rng.Value()*.001f,64+rng.Value()*.005f};
            if (rng.Next()&1) { t.w=.9238795f; t.y=.38268343f; }
            t.scale=.75f+float(rng.Next()%16)*.0625f;
            t.visual=(rng.Next()%13)!=0;
        }
        Target& a=c.items[0];
        Target& b=c.items[1];
        Target& prop=c.items[2];
        switch ((i/2)%16) {
        case 0: b.p=a.p; break;
        case 1: b.flag=true; break;
        case 2: b.dead=true; break;
        case 3: b.mask=2;break;
        case 4: b.parent=0;a.mask|=8;break;
        case 5: b.parent=0;a.mask|=16;break;
        case 6: prop.parent=0;a.mask|=32;prop.mask=0;break;
        case 7: b.parent=0;a.mask|=32;break;
        case 8: prop.mask=2;break;
        case 9: prop.mask=6;break;
        case 10: c.items[3].busy=true; c.items[3].mask|=64; break;
        case 11: b.built=true;c.upgrade=c.match=true;break;
        case 12: b.built=true;c.upgrade=true;break;
        case 13: b.built=a.dead=c.upgrade=c.match=true;break;
        case 14: a.p=prop.p; break;
        case 15: for (auto& t:c.items) t.visual=false; break;
        }
        Test test(c);
        for (U target=0;target<4;++target) {
            for (float dx:{0.f,5.f,15.f,40.f}) {
                auto hit=test.Pick(c.items[target].p,dx,dx==40.f?100.f:4.f);
                std::printf("%x ",hit);
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace picktest
