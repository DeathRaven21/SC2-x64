#pragma once
#include "GameSort.h"
#include "ShadowFit.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <vector>

namespace Moho::draw::shadow {
// Silhouette scratch records retain their original corner number. The lower
// chain marks discarded points in the sorted array for the return sweep.
struct HullVertex {
    Point2 point{};
    unsigned index=0;
    bool removed=true;                                                       // 0xa09f10
    HullVertex* source=nullptr;                                              // x86 +0x10

    HullVertex()=default;
    HullVertex(const HullVertex& other) { *this=other; }
    HullVertex& operator=(const HullVertex& other) {                            // 0xa0a570
        point={gpg::LoadX87(other.point.x),gpg::LoadX87(other.point.y)};
        index=other.index;
        removed=other.removed;
        source=other.source;
        return *this;
    }
};
using HullVertices=std::vector<HullVertex>;

struct HullOrder {
    bool operator()(const HullVertex& a,const HullVertex& b) const {
        return Before(a.point,b.point);
    }
};

inline void SortHull(HullVertices& vertices,int budget) {                      // 0xa109a0
    GameSort(vertices.begin(),vertices.end(),budget,HullOrder{});
}

inline void InsertHull(HullVertices& v,std::size_t pos,std::size_t n,HullVertex point) {
    if (pos>v.size()) throw std::out_of_range("hull insertion index");
    if (!n) return;
    constexpr auto limit=0xffffffffu/20;                                      // 0xa0fd60
    const auto total=SimVectorCount<20>(v.size()+SimVectorCount<20>(n));
    if (total>v.capacity()) {
        auto grow=v.capacity()+v.capacity()/2;
        v.reserve(grow<=limit ? std::max(grow,total) : total);
    }
    v.insert(v.begin()+pos,n,point);                                           // 0xa0fdb0
}

inline void ResizeHull(HullVertices& v,std::size_t n,const HullVertex& value={}) {
    if (n>v.size()) InsertHull(v,v.size(),n-v.size(),value);                   // 0xa0f8a0
    else if (n<v.size()) v.resize(n);
}
} // namespace Moho::draw::shadow
