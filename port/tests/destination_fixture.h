#pragma once
#include "mapplacement_fixture.h"
#include <initializer_list>
namespace destination {
using namespace placement;
struct Trial : Sample {
    Vector3 point{},direction{},old{};
    U layer,requested,tick,tag;
    bool unrestricted,flying,warp,shortcut,queued;
    float radius;
    explicit Trial(U i):Sample(i) {
        auto value=[&](){ return float(int(Next()%65)-16)*.5f; };
        auto p=[&](){ return Vector3{value(),value(),value()}; };
        point=p();old=p();
        switch(i%5) {
        case 0:case 1:direction={};break;
        case 2:direction={0,-0.f,.0000001f};break;
        case 3:direction={1,0,0};break;
        case 4:direction=p();break;
        }
        if (i%9==0) point=old;
        layer=i%7?1u<<(i%5):0;
        requested=i%4==0 ? 0:1u<<((i/5)%5);
        unrestricted=Next()&1;flying=Next()&1;queued=Next()%3==0;
        tick=Next();tag=Next();warp=i%3==1;shortcut=!warp && (i%6==2 || i%6==0);
        radius=i%11 ? float(Next()%16): -1.f;
    }
};
inline void Raw(const void* p,U n) {
    for (U i=0;i<n;++i) {
        U v;std::memcpy(&v,static_cast<const char*>(p)+i*4,4);
        std::printf("%x,",v);
    }
}
template<class Engine> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    Engine e;
    for (U i=0;i<n;++i) {
        e.Test(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace destination
