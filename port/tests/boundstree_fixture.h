#pragma once
#include "visibility_fixture.h"
#include <cmath>

namespace tree {
inline constexpr int64_t Seconds=1700000210;
inline constexpr U Ticks=79424;
struct Obb {
    gpg::Vector3 center,axes[3],extent;
};

template<class T> int BoundsTreeRun(int count) {
    T db;
    Sequence r;
    for (int i=0;i<count;++i) {
        int slot=r.Pick(Slots);
        Box box=r.Bounds(96,96);
        auto step=i%413;
        if (!step) db.Clear();
        if (step<4) {
            slot=step;
            // Difference in the bottom Z bit with identical X and Y.
            auto z=step<2 ? 1.f : std::nextafter(1.f,2.f);
            box={{0,0,z},{2,2,z}};
        } else if (step%17==1) box={{-128,-128,-128},{128,128,128}};
        if (!db.Has(slot)) db.Add(slot,box);
        else if (r.Pick(5)==0) db.Remove(slot);
        else db.Update(slot,box);
        std::printf("%d",i);
        db.Show();

        auto q=r.Bounds(96,96);
        if (i%3==0) q={{0,-12,0},{128,128,128}};
        gpg::Sphere radius{{32,16,32},float(r.Pick(120))};
        gpg::Plane planes[7]={{{1,0,0},q.high.x},{{-1,0,0},-q.low.x},
                              {{0,1,0},q.high.y},{{0,-1,0},-q.low.y},
                              {{0,0,-1},-q.low.z},{{0,0,1},q.high.z},{{0.5f,-1,0.5f},23}};
        Obb obb{{q.low.x,q.low.y,q.low.z},{{0.6f,0,-0.8f},{0,1,0},{0.8f,0,0.6f}},
                {float(r.Pick(120)+1),float(r.Pick(43)+1),float(r.Pick(90)+1)}};
        db.Queries(q,obb,radius,planes,r.Pick(8),i);
        db.Show();
        std::puts("");
    }
    std::printf("random %u\n",db.Next());
    return 0;
}
} // namespace tree
