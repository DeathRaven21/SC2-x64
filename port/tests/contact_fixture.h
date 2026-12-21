#pragma once
#include "path_search.h"
#include <initializer_list>

namespace contact {
using namespace pathsearch;
struct Vec { float x,z; };
struct Item {
    U id,mask,group,state,priority,mode,flags,forced,slot,goalCell,brake;
    float radius,padding,dist,angle;
    Vec pos,dir,facing,goal,slotPos,push,correction,avoid;
    Cell current,previous;
};
struct Trial {
    Item a{},b{};
    U seed,formation;
    U Next() { seed=seed*1664525u+1013904223u;return seed>>8; }
    float Scalar() { return float(int(Next()%401)-200)*.0078125f; }
    Vec Vector() { return {Scalar(),Scalar()}; }
    explicit Trial(U i):seed(i*5749u+0xb45990) {
        for (auto* x : {&a,&b}) {
            x->id=Next();x->mask=i%7 ? 1:Next()&15;
            x->state=Next()%8;x->group=Next()%3;
            x->priority=Next()%4;x->mode=Next()%4;
            x->flags=Next();x->forced=Next()%5==0;
            x->slot=Next()&3;x->goalCell=Next()&3;x->brake=Next()%2;
            x->radius=float(Next()%25)*.125f;x->padding=float(Next()%19)*.125f;
            x->dist=i%4 ? float(Next()%160):100;
            x->angle=Scalar();
            x->dir=Vector();x->facing=Vector();
            x->push=Vector();x->correction=Vector();x->avoid=Vector();
            x->current=Point(10,11);
            x->previous=Next()%2 ? x->current:Point(8+Next()%5,9+Next()%5);
            x->pos=Vector();x->goal=Vector();x->slotPos=Vector();
        }
        if (i%9==0) a.pos=b.pos;
        if (i%13==0) { a.pos={1,0};b.pos={0,0};a.radius=b.radius=.5f; }
        if (i%17==0) { a.pos={-.00001f,0};b.pos={0,.00002f}; }
        if (i%5==1) { a.mode=b.mode=0;a.priority=b.priority; }
        if (i%5==2) { a.goal=b.pos;b.goal=a.pos; }
        if (i%5==3) { a.pos={-2,3};a.slotPos={22,14}; }
        if (i%5==4) { a.padding=b.padding=2.f;a.radius=b.radius=.25f; }
        formation=Next()&3;
    }
};
inline void Out(U x) { std::printf("%x,",x); }
inline void Float(float x) { Out(Bits(x)); }
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):32768;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Driver d;
        d.Test(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace contact
