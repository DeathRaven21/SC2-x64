#pragma once
#include "cmddestination_fixture.h"

namespace melee {
using namespace destination;
inline void Show(U n) { std::printf(" %x",n); }
inline void Cell(int x,int z) { Show(U(std::uint16_t(x)) | U(std::uint16_t(z))<<16); }
inline constexpr char source[]="hits=0 actor={OnAssignedFocusEntity=function() hits=hits+1 end}";
struct Trial : Data {
    U n,enemy,contact,focus,extra,selected,event;
    bool ground,group,mobile,multistep,blind,invalid;
    float range;
    explicit Trial(U i) : Data(i),n(i) {
        enemy=Next();contact=Next();focus=Next();extra=Next();
        selected=1+Next()%(actors-1);event=i%11;
        ground=i%4==1;group=i%2;mobile=i%3==1;multistep=i%5==0;
        range=2+Next()%15;blind=i%13==2;invalid=i%9==3;
        if (i%3==0) {
            actor[0].p={7.5f,0,7.5f};actor[1].p={9.5f,0,7.5f};
            hull.center=actor[1].p;
            actor[1].dead=false;enemy|=2;contact|=2;selected=1;
            range=9;ground=false;
        }
        actor[0].dead=false;
        for (U j=0;j<actors;++j) {
            actor[j].linked=false;actor[j].layer=1;actor[j].transport=false;
        }
    }
    bool Enemy(U i) const { return (enemy>>i)&1; }
    bool Seen(U i) const { return !blind && ((contact>>i)&1); }
    bool Attacking(U i) const { return (focus>>i)&1; }
    bool Engaged(U i) const { return (extra>>i)&1; }
    bool Melee(U i) const { return (extra>>(i+7))&1; }
};
template<class Runner> int Run(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):4096;
    Runner r;
    for (int i=0;i<n;++i) {
        std::printf("%d",i);
        Trial d(i);
        r.Start(d);
        r.Measure(d);
        r.Choose(d);
        r.Snapshot();
        r.Events(d);
        r.Snapshot();
        r.End();
        std::puts("");
    }
    return 0;
}
} // namespace melee
