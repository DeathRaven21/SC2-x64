#pragma once
#include "buildcheck_fixture.h"

namespace destination {
using namespace placement;
using buildcheck::Board;
using buildcheck::B;
constexpr U actors=7;
struct Actor {
    Vector3 p{};
    U layer=1,ordinal=0;
    bool dead=false,built=false,transport=false,moving=false,attached=false,linked=false;
};
struct Hull {
    Vector3 center,axis[3],extent;
};
struct Data : Board {
    Footprint carrier{};
    Hull hull{};
    U shape=0;
    Actor actor[actors];
    Rect2i allowed{0,0,dim,dim},held{},busy{};
    Rect2f excluded{};
    Vector3 point{};
    U agent=0;
    bool fly=false,alt=false,full=false,loading=false;
    int step=1;
    explicit Data(U i) : Board(i) {
        origin={};
        fly=i%6==1;
        alt=(i&8)!=0;
        agent=Next()%3;
        full=Next()%2!=0;
        loading=i%11==0;
        step=int(Next()%5)-1;
        auto size=[&] { return B(1+Next()%3); };
        if (i%5) {
            primary={size(),size(),15,0,0,-50,50};
            alternate={size(),size(),15,0,0,-50,50};
            if (i%7) fill=false;
        }
        if (i%3==1) {
            std::fill_n(heights,(dim+1)*(dim+1),256);
            active=fly;
            water=1;
            for (int z=0;z<=dim;++z)
                for (int x=7;x<=dim;++x) heights[z*(dim+1)+x]=512;
        }
        if (i%13==0) std::fill_n(costs[0],dim*dim,255);
        if (i%13==1) std::fill_n(costs[0],dim*dim,42);
        if (i%13==2) std::fill_n(costs[0],dim*dim,75);
        if (i%4) allowed={1,2,14,15};
        if (i%7==0) held={1,1,3,3};
        else if (i%7!=1) held={6,5,9,8};
        if (i%4) busy={7,6,10,9};
        if (i%9==1) busy={0,0,dim,dim};
        if (i%4==1) excluded={4,4,6,7};
        if (i%4==2) excluded={6,6,8,8};
        if (i%31==0) excluded={-10,-10,25,25};
        auto coord=[&] { return (int(Next()%80)-8)*.25f; };
        point=i%3 ? Vector3{coord(),float(int(Next()%13)-6),coord()}:Vector3{7.5f,3,7.5f};
        static const U layer[]{1,2,4,8,16};
        for (U j=0;j<actors;++j) {
            auto& a=actor[j];
            U f=Next();
            a.p=buildcheck::Position(i,j);
            a.layer=layer[f%5];
            a.ordinal=1+f%3;
            a.dead=f%13==0;
            a.built=f%17==0;
            a.attached=f%7==0;
            a.linked=(f&4)!=0;
            a.transport=(f&8)!=0;
            a.moving=(f&16)!=0;
            if (j && i%3==0) a.p=j==1 ? Vector3{7,0,7}:Vector3{14,0,14};
        }
        carrier={size(),size(),15,0,0,-50,50};
        shape=i%7==0?0:1+i%2;
        float ca=(i&2)?.8f:1.f,sa=(i&2)?.6f:0.f;
        hull={actor[1].p,{{ca,0,sa},{0,1,0},{-sa,0,ca}},
              {carrier.sx*.5f,1,carrier.sz*.5f}};
        actor[0].linked=false;
        actor[0].layer=fly ? 16:layer[Next()%4];
        if (i%3==0) {
            actor[0].p={7.5f,0,7.5f};
            actor[0].transport=i%2!=0;
        }
    }
};

template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Data data(i);
        d.Begin(data);
        Word(i);
        for (auto r:{Rect2i{1,1,3,3},Rect2i{6,5,8,7},Rect2i{8,7,9,8},Rect2i{10,10,11,11}})
            Word(d.Area(r));
        for (auto p:{Pos{6,6},Pos{0,1},Pos{10,9},Pos{8,5}}) {
            Word(d.Clear(p,0));
            Word(d.Clear(p,1));
        }
        d.Attack(i,data);
        auto q=data.point;
        Word(d.Adjust(q,data));
        Point(q);
        for (auto r:{Rect2i{1,1,3,3},Rect2i{6,5,7,6},Rect2i{8,7,9,8},Rect2i{10,10,11,11}})
            Word(d.Any(r));
        for (bool hull:{false,true}) {
            Pos p=data.cell;
            Word(d.BoardAt(p,hull));
            Word(U(std::uint16_t(p.x)) | U(std::uint16_t(p.z))<<16);
        }
        d.GuardArea(i,data);
        // Keep the reference unit in the central cells while testing
        // a full footprint reservation and the cached second request.
        if (i%3==0) d.EscortArea();
        std::puts("");
    }
    return 0;
}
} // namespace destination
