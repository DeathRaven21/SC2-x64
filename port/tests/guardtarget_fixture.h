#pragma once
#include "float_fixture.h"

namespace guard {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
inline void Vec(const void* p) {
    U words[3];
    std::memcpy(words,p,sizeof words);
    for (auto w:words) Show(w);
}
enum Groups : unsigned {
    factory=1,shield=2,silo=4,rebuilder=8,engineer=16,transport=32,ferry=64,noform=128,pod=256
};
inline U Group(const char* name) {
    const char* keys[]={"FACTORY","SHIELD","SILO","REBUILDER","ENGINEER",
                        "TRANSPORTATION","FERRYBEACON","NOFORMATION","POD"};
    for (U i=0;i<9;++i) if (!std::strcmp(keys[i],name)) return 1u<<i;
    return 0;
}
struct Data {
    U own,other,count,group,mode,goal,prior,status;
    bool tracking,bypass;
    float radius,speed,dirX,dirZ;
    bool point,ownMoving,otherMoving,building,upgrading,builder,unpack,immobile,navigator,attacker;
    float range,x,z,w,h,margin;
    explicit Data(U n) {
        auto seed=n*2654435761u;
        auto pick=[&](U max) { return ((seed=seed*1664525u+1013904223u)>>11)%max; };
        U types[]={0,engineer,factory,engineer|rebuilder,transport,engineer,engineer|noform,pod};
        U targets[]={0,factory,engineer,transport,ferry,shield,silo,0};
        own=types[n%8];
        other=targets[(n/8)%8];
        point=pick(7)==0;
        count=1+pick(2);
        ownMoving=pick(2);otherMoving=pick(2);
        building=pick(2);upgrading=pick(2);builder=pick(2);
        unpack=pick(2);immobile=pick(2);navigator=pick(2);attacker=pick(2);
        range=1.f+.25f*pick(56);
        x=3.f+.125f*pick(200);z=3.f+.125f*pick(200);
        w=1.f+.5f*pick(15);h=1.f+.5f*pick(15);
        margin=.25f*pick(48);
        group=pick(5);
        mode=pick(7);
        status=pick(3);
        tracking=pick(3)!=0;
        bypass=!group && pick(2);
        goal=pick(3)?0xffffffffu:pick(32)+65536u*pick(32);
        prior=pick(3)?0xffffffffu:pick(32)+65536u*pick(32);
        radius=pick(7)*.25f;
        speed=1+.25f*pick(40);
        dirX=(int(pick(17))-8)*.125f;
        dirZ=(int(pick(17))-8)*.125f;
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    Runner::Init();
    int n=argc>1?std::atoi(argv[1]):4096;
    for (int i=0;i<n;++i) {
        std::printf("%d",i);
        Data d(i);
        Runner r(d);
        r.Snapshot(d.margin);
        r.Move();
        r.Step(d,i);
        r.Begin();
        r.Retarget(!d.point);
        r.Snapshot(3);
        r.Destroy();
        std::puts("");
    }
    Runner::Finish();
    return 0;
}
} // namespace guard