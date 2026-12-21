#pragma once
#include "spatialtree.h"
#include "spatialquery_fixture.h"
#include "../src/moho/Frustum.h"
namespace tree {
struct NativeQuery : Native {
    bool Empty() { return db.Empty(); }
    void Record(Digest& h,const SpatialTree::Results& result) {
        h.Add(U(result.size())); h.Add(U(result.capacity()));
        for (auto* p:result) h.Add(p ? U(static_cast<SpatialTreeEntry*>(p)-slots)+1 : 0);
    }
    void CheckQueries(U flags,const Box& q,const Ray& ray,int i) {
        Digest h;
        h.Add(Empty());
        gpg::fastvector_n<void*,2> result;
        if (i%2) *result.mEnd++=nullptr;
        auto n=db.Query(flags,result);
        Check(n==result.size());
        Record(h,result);
        n=db.Query(flags,Convert(q),result);
        Check(n==result.size());
        Record(h,result);
        draw::Ray r{{ray.origin.x,ray.origin.y,ray.origin.z},{ray.direction.x,ray.direction.y,ray.direction.z},
                    ray.low,ray.high};
        n=db.Query(flags,r,result);
        Check(n==result.size());
        Record(h,result);
        gpg::fastvector_n<gpg::AxisAlignedBox,2> debug;
        db.DebugBounds(debug);
        h.Add(U(debug.size())); h.Add(U(debug.capacity()));
        h.Data(debug.begin(),int(debug.size())*6);
        std::printf("%d %08x %u %u\n",i,h.word,U(result.size()),U(debug.size()));
    }
};
} // namespace tree
