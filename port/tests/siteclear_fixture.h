#pragma once
#include "creation_site.h"

namespace sitetest {
struct Mover {
    bool live,ally,hasMotion,different,force,hasNavigator;
    U layer;
    Rect2i prior;
    Mover(U i,U j) {
        U f=Flags(i,j);
        bool crowd=i%7==0;
        live=crowd || (f&3)!=3;
        ally=crowd || (f&0xc)!=0xc;
        hasMotion=crowd || (f&0x30)!=0x30;
        different=!crowd && (f&0x40);
        force=f&128;
        hasNavigator=(f&0x700)!=0x700;
        layer=crowd ? 1:1u<<((f>>11)%5);
        prior=(f&0x3000)==0x1000 ? Rect2i{2,3,4,5}:Rect2i{};
    }
};
inline void Area(Rect2i a) { std::printf("%d,%d,%d,%d",a.x0,a.y0,a.x1,a.y1); }
inline bool Destination(U j,Rect2i goal,const Rect2i& reservation) {
    std::printf(" G%u:",j);
    Area(goal);
    std::printf("/");
    Area(reservation);
    return j%3!=0;
}
inline void Record(Rect2i area,bool flag) {
    std::printf(" %d:",flag);
    Area(area);
}
template<class Driver> int Evacuations(U n) {
    auto d=std::make_unique<Driver>();
    for (U i=0;i<n;++i) {
        Board b(i);
        if (i%3) {
            b.active=false;
            b.blockX=-1;
            b.mask=0;
            b.fill=false;
        }
        d->Start(i,b);
        d->Size(i%5 ? 2:1,i%6 ? 2:3);
        std::printf("%u ",i);
        d->List(i);
        d->Fill({0,0,dim,dim},i%11==0);
        if (i%4==1) d->Fill(b.area,true);
        for (U j=0;j<nUnits;++j) d->Configure(j,Mover(i,j));
        constexpr Rect2i areas[]{{6,6,10,10},{4,3,12,11},{0,0,15,15},{5,5,9,9},{0,0,3,3}};
        d->Evacuate(areas[i%5]);
        U hash=0;
        for (int z=0;z<dim;++z) for (int x=0;x<dim;++x) hash=hash*31+d->Occupied(x,z);
        std::printf(" %08x",hash);
        d->Finish();
    }
    return 0;
}
} // namespace sitetest
