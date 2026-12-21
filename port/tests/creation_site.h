#pragma once
#include "buildcheck_fixture.h"
#include <memory>
namespace sitetest {
using namespace placement;
using buildcheck::Board;
constexpr U nUnits=18;
struct Box { Vector3 center,axes[3],extent; };
inline Box AxisBox(Vector3 center,Vector3 extent,U i) {
    if (i&1) return {center,{{.8f,0,.6f},{0,1,0},{-.6f,0,.8f}},extent};
    return {center,{{1,0,0},{0,1,0},{0,0,1}},extent};
}
inline U Flags(U i,U j) { return buildcheck::Flags(i,j); }
inline U Ordinal(U f) { return 32+U((f&0x180)==0x180); }
inline U Layer(U f) { return (f&12)==12 ? 16:1; }
inline bool Loaded(U j) { return j%3!=0; }
inline Vector3 Position(U i,U j) {
    if (i%7==0) return {float(j%3+6),0,float((j%5)+6)};
    return buildcheck::Position(i,j);
}
inline void Hits(U type,U j,float depth) {
    std::printf("%x:%u:%x ",type,j,Bits(depth));
}
template<class Driver> int Cases(U n) {
    auto d=std::make_unique<Driver>();
    for (U i=0;i<n;++i) {
        Board b(i);
        if (i%3) {
            b.restriction=1;
            b.primary={2,2,15,0,0,-50,50};
            b.layers=15;
            b.mobile=int(i%2);
            b.center={float(2+int((i*17)%12))+.5f,8.25f};
            if (i%4==0) b.center={0,5};
        }
        d->Start(i,b);
        std::printf("%u ",i);
        d->Test(AxisBox({8,0,8},i%3 ? Vector3{3,15,3}:Vector3{10,15,10},i));
        d->Test(AxisBox({b.center.x,0,b.center.z},{1,2,1},i+1));
        for (float radius:{.125f,2.9999998f,3.f,3.0000002f,4.5f,15.f})
            d->SphereQuery({8,float(i%3)-1,8},radius,0x100);
        d->SphereQuery({b.center.x,0,b.center.z},3.25f,(i%5)?0x100:0x200);
        for (int j=0;j<4;++j) {
            int p=int(i%10);
            Rect2i area{p,p,p+4,p+4};
            std::printf(" %u",d->Clear(area,j));
        }
        for (int j=0;j<4;++j) {
            auto c=b.center;
            bool ok=d->Find(c,b,j,i);
            std::printf(" %d/%x/%x",ok,Bits(c.x),Bits(c.z));
        }
        d->Finish();
    }
    return 0;
}
} // namespace sitetest
