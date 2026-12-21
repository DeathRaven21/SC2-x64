#pragma once
#include "spatialquery_fixture.h"
#include "../include/gpg/Collision.h"

namespace tree {
struct View {
    gpg::Plane planes[8];
    int n;
    gpg::Vector3 direction;
    gpg::Vector4 span;
    gpg::Sphere limit;
};
template<class Tree> int Visibility(int count) {
    Tree db;
    Sequence r;
    for (int i=0;i<count;++i) {
        int side=128<<((i/512)%4);
        if (i%512==0) Populate(db,r,side);
        int k=r.Pick(Slots);
        if (i%7==1) db.Key(k,r.Key());
        else if (i%7==2) db.Move(k,r.Bounds(side,side));
        unsigned flags=i%3==0 ? 0xf00 : unsigned(r.Pick(16)<<8);
        auto q=r.Bounds(side,side);
        if (i%4==1) q={{-256,-128,-256},{2048,512,2048}};
        if (i%4==2) q={{1,0,2},{100,12,128}};
        View v{{{{-1,0,0},-q.low.x},{{1,0,0},q.high.x},
                {{0,1,0},q.high.y},{{0,-1,0},-q.low.y},
                {{0,0,1},q.high.z},{{0,0,-1},-q.low.z},
                {{0.5f,0.25f,-0.25f},64},{{-1,0,1},32}},
               r.Pick(9),{r.Key(),r.Key(),r.Key()},{r.Key()/64,r.Key()/64,r.Key()/64,r.Key()},
               {{float(r.Pick(side)),float(r.Pick(16)),float(r.Pick(side))},float(r.Pick(side))}};
        if (i%5==2) v.limit={{1,2,3},17};
        if (i%5==0) v.limit={{0,0,0},4096};
        if (i%19==5) v.span={0,0,0,2};
        db.VisibilityChecks(v,flags,i);
    }
    return 0;
}
} // namespace tree
