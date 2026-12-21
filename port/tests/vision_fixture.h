#pragma once
#include "float_fixture.h"
#include <array>

namespace visiontest {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool value) { if (!value) std::abort(); }

// Pair the ordered children with parent checks. The heap addresses may differ.
template<class Node>
unsigned Tree(const Node* n) {
    Print(U(n->dynamic)+2*U(n->allied));
    Print(n->from); Print(n->to);
    unsigned count=1;
    for (auto* c=n->FirstChild();c;c=c->NextSibling()) {
        Check(c->Parent()==n);
        Print(U(n->Contains(*c)));
        count+=Tree(c);
    }
    Print(count);
    return count;
}

template<class DB>
void Cases(int argc,char** argv) {
    using Point=typename DB::Point;
    using Box=typename DB::Box;
    const unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x00a1bb90};
    for (unsigned i=0;i<count;++i) {
        const float width=i&1 ? 512.f : 256.f,height=i&2 ? 512.f : 256.f;
        const float x=width*.25f,y=height*.25f;
        DB db(width,height,i);
        if (i%128==0) {
            // Five stationary nodes occupy the first slots in a 500-node block.
            // Releasing a node sends it behind all other unused slots.
            const Point center{x,y};
            db.Create(0,center,center);
            const auto* original=db.Slot(0);
            db.Release(0);
            for (unsigned j=0;j<495;++j) db.Create(j,center,center);
            Check(db.Capacity()==500 && db.Slot(494)==original);
            db.Clear();
        }
        const unsigned n=i%128==0 ? 518 : 10+i%7;
        auto point=[&] { return Point{float(rng.Next()%unsigned(width)),float(rng.Next()%unsigned(height))}; };
        auto snapshot=[&](float t) {
            Check(Tree(db.Root())==5+db.Live());
            Print(db.Capacity());
            Box box{{x+27,y+19},{{.6f,.8f},{-.8f,.6f}},{32,48}};
            db.Query(t,box);
        };
        const Point a{x,y},b{x+6,y+3};
        db.Create(0,a,b);
        db.Move(0,a,b,42,true);
        db.Create(1,a,b);
        db.Move(1,a,b,21,true);
        db.Create(2,a,b);
        db.Move(2,a,b,8,true);
        db.Create(3,a,b);
        db.Move(3,{x+22,y},{x+30,y+3},3,true);
        db.Create(4,a,b);
        db.Move(4,{x+5,y},{x+9,y+4},3,true);
        for (unsigned j=5;j<n;++j) {
            Point p=point(),q=point();
            db.Create(j,p,q);
            if (j%5!=0) db.Move(j,p,q,float(rng.Next()%29),j%3!=0);
        }
        snapshot(0);
        db.Move(0,a,b,42,false);
        db.Move(1,a,b,21,false);
        snapshot(.25f);
        // Shrinking an enclosing node need not reparent its children.
        db.Move(1,a,b,2,false);
        snapshot(.125f);
        db.Release(1);
        db.Release(3);
        db.Move(0,{width-5,height-10},b,10,true);
        db.Move(5,{width,height},{0,0},33,true);
        snapshot(.5f);
        db.Create(3,a,b);
        db.Move(3,a,b,0,true);
        for (unsigned j=6;j<n;j+=3) db.Release(j);
        snapshot(1);
        if (n>500) db.Grow();
        db.Clear();
        snapshot(.375f);
        std::putchar('\n');
    }
}
} // namespace visiontest
