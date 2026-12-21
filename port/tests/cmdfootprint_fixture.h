#pragma once
#include "cmddestination_fixture.h"

namespace cmdfootprint {
using namespace placement;

template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        destination::Data s(i);
        // Keep the unit's full footprint inside the reservation mask. Goal
        // and line endpoints also cover anchors outside the map.
        auto axis=[&] { return 4.f+float(s.Next()%33)*.25f; };
        s.actor[0].p=i%3 ? Vector3{axis(),float(int(i%11)-5),axis()}:Vector3{7.5f,0,7.5f};
        d.Begin(s);
        Word(i);
        auto a=s.cell,b=s.end;
        int x=a.x,z=a.z;
        for (auto r:{s.area,s.held,s.busy,Rect2i{x,z,x+1,z+1},Rect2i{x-1,z-1,x,z},
                     Rect2i{x+1,z,x+2,z+1},Rect2i{x,z,x,z+1},Rect2i{x+1,z,x,z+1}})
            for (bool strict:{false,true}) Word(d.Intersect(r,a,strict));
        for (auto q:{b,a,Pos{a.x,b.z},Pos{b.x,a.z},Pos{0,0},Pos{15,15}}) {
            Word(d.Trace(a,q));
            Word(d.Trace(q,a));
        }
        for (auto p:{s.point,s.actor[0].p,s.actor[1].p,Vector3{0,0,0},Vector3{7.5f,7,8.5f}}) {
            Word(d.PathTo(p));
            Word(d.CenterAt({p.x,p.z}));
        }
        for (bool attached:{false,true}) {
            Word(d.Standing(attached));
            Word(d.Any(s.held));
            Word(d.Any(s.busy));
        }
        std::puts("");
    }
    return 0;
}
} // namespace cmdfootprint
