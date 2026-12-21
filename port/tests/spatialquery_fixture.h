#pragma once
#include "spatialtree_fixture.h"
namespace tree {
struct Ray { Vec origin,direction; float low,high; };
template<class Tree> void Populate(Tree& db,Sequence& r,int side) {
    for (int i=0;i<Slots;++i) db.Detach(i);
    db.Resize(side,side);
    for (int i=0;i<Slots;++i) {
        unsigned flags=r.Flags();
        db.Attach(i,flags);
        db.Key(i,r.Key());
        if (i%17) db.Move(i,r.Bounds(side,side));
    }
    for (int i=0;i<510;++i) db.Move(1,{{2,5,2},{float(755-i),8,12}});
}
template<class Tree> int Queries(int n) {
    Tree db;
    Sequence r;
    std::printf("empty=%d\n",db.Empty());
    for (int i=0;i<n;++i) {
        int side=128<<((i/256)%4);
        if (!(i%256)) Populate(db,r,side);
        int k=r.Pick(Slots);
        if (i%9==0) db.Detach(k);
        else if (!db.Has(k)) db.Attach(k,r.Flags());
        else if (i%4==3) db.Key(k,r.Key());
        else db.Move(k,r.Bounds(side,side));
        U flags=(i%11==0) ? 0xf00 : U(r.Pick(16))<<8;
        auto q=r.Bounds(side,side);
        if (i%7==1) q={{-128,-256,-128},{2048,256,2048}};
        if (i%7==2) q={{0,-32,0},{2,5,2}};
        Ray ray{q.low,{float(r.Pick(256)-128),float(r.Pick(128)-64),float(r.Pick(256)-128)},0.f,10.f};
        if (i%5==0) ray={{2,5,-64},{0,0,1},0,10000};
        if (i%17==3) ray.high=-1;
        db.CheckQueries(flags,q,ray,i);
    }
    return 0;
}
} // namespace tree
