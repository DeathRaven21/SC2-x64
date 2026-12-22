#pragma once
#include "creation_site.h"
namespace flattentest {
using namespace sitetest;
inline void PrintWarp(U unit,Vector3 p) {
    std::printf(" w%u:%x,%x,%x",unit,Bits(p.x),Bits(p.y),Bits(p.z));
}
inline void PrintRect(const Rect2i& r) { std::printf(" %d,%d,%d,%d",r.x0,r.y0,r.x1,r.y1); }
template<class Map>
void PrintTerrain(Map& map) {
    U sum=0;
    for (int i=0;i<map.Width()*map.Height();++i) sum=sum*31+map.Data()[i];
    std::printf(" %x",sum);
    for (int n=1;n<=map.LevelCount();++n) {
        auto& l=map.GetLevel(n);
        sum=0;
        for (int i=0;i<l.width*l.height;++i) {
            sum=sum*31+l.ranges[i].low;
            sum=sum*31+l.ranges[i].high;
        }
        std::printf("/%x",sum);
    }
}
inline bool Destroyed(U f) { return ((f>>10)&7)==0; }
inline U OnLayer(U f) { return 1u<<((f>>3)%5); }
inline bool HasMotion(U f) { return (f&16)!=0; }
template<class Driver> int Run(U count) {
    auto driver=std::make_unique<Driver>();
    for (U i=0;i<count;++i) {
        Board b(i);
        driver->Start(i,b);
        std::printf("%u",i);
        auto f=sitetest::Flags(i,2);
        int x=int(f%22)-3,z=int((f>>4)%22)-3;
        float h=i%5 ? float(i*211%2013)*.03125f:-.25f;
        driver->Flatten({x,z,x+int(f>>8&7)-1,z+int(f>>11&7)-1},h);
        driver->Flatten({6,7,9,9},h+.25f);
        driver->Flatten({5,5,4,4},99.f);
        if (i%3==0) driver->Flatten({0,0,20,20},i%2 ? 555.f:13.125f);
        driver->Finish();
        std::puts("");
    }
    return 0;
}
} // namespace flattentest
