#include "creation_world.h"
#include "../siteclear_fixture.h"

namespace sitetest {
struct Nav {
    U vt,unit,index;
    static bool __thiscall Goal(Nav* self,const Rect2i* area,bool flag) {
        Rect2i zero{};
        Check(!flag && !Word(P(area)+32) && !std::memcmp(area+1,&zero,sizeof zero));
        return Destination(self->index,*area,*reinterpret_cast<Rect2i*>(self->unit+0x8b4));
    }
};
struct Evac : Original {
    Nav nav[nUnits]{};
    U methods[5]{};
    U reservations=world.Obj()+0x50160;
    Evac() {
        methods[4]=P(reinterpret_cast<void*>(Nav::Goal));
        Call(0xb5a790,{reservations,dim},{dim});
    }
    ~Evac() { Call(0xb5a800,{0,reservations}); }
    void Size(U x,U z) {
        for (auto& item:bp) item.data[0xdc/4]=0x000f0000|(z<<8)|x;
    }
    void Configure(U j,const Mover& attributes) {
        U p=units[j].Obj();
        Word(p+0x18c)=attributes.live ? 0:256;
        Word(p+0x1b0)=attributes.ally ? P(this):0;
        Word(p+0x758)=attributes.hasMotion ? P(this):0;
        Word(p+0x154)=attributes.layer;
        auto* previous=reinterpret_cast<Vector3*>(p+0xcc);
        *previous=*reinterpret_cast<Vector3*>(p+0xb0);
        if (attributes.different) previous->z+=1.f;
        *reinterpret_cast<bool*>(p+0x9af)=attributes.force;
        *reinterpret_cast<bool*>(p+0x9b3)=true;
        *reinterpret_cast<Rect2i*>(p+0x8b4)=attributes.prior;
        nav[j]={P(methods),p,j};
        Word(p+0x858)=attributes.hasNavigator ? P(nav+j):0;
    }
    void List(U i) {
        spatial32::List<U,2> v;
        for (U k=0;k<5;++k) {
            U ids[8];
            for (U j=0;j<8;++j) ids[j]=units[(k+j)%nUnits].Obj();
            U count=((i+k*3)>>k)%9,at=(i+k*67)%(v.last-v.first+1);
            Call(0x705f90,{P(&v)},{P(v.first+at),P(ids),P(ids+count)});
        }
        std::printf("[%u]",unsigned(v.capacity-v.first));
        for (U u:v) std::printf("%c",char('a'+(u-P(units))/sizeof(units[0])));
    }
    void Fill(Rect2i r,bool occupied) { Call(0x83bf90,{0,P(&r),0,0,0,reservations},{U(occupied)}); }
    bool Occupied(int x,int z) { return Call(0x83bf50,{0,U(x),U(z)},{reservations})&255; }
    void Evacuate(Rect2i area) {
        Call(0x7047e0,{},{P(&sim),P(this),P(&area)});
        for (auto& u:units)
            Record(*reinterpret_cast<Rect2i*>(u.Obj()+0x8b4),*reinterpret_cast<bool*>(u.Obj()+0x9b3));
    }
};
} // namespace sitetest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x10677f0);
    return sitetest::Evacuations<sitetest::Evac>(argc>1 ? std::atoi(argv[1]):512);
}
