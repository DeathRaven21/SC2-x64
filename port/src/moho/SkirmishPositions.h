#pragma once
#include "PositionList.h"
#include "SimVectorCount.h"

namespace Moho {
// The utility owns the point arrays. Bases and defensive points keep the
// smaller index records keyed by the two engineer blueprint parameters.
struct SkirmishPositionIndex {
    int jumps=0,step=0;
    unsigned index=0;
};
struct SkirmishPositions {
    SkirmishPositions()=default;
    SkirmishPositions(const SkirmishPositions& src) { *this=src; }             // 0x942f80
    SkirmishPositions& operator=(const SkirmishPositions& src) {               // 0x945ed0
        center=LoadPosition(src.center);
        AssignPositions(points,src.points);
        jumps=src.jumps;
        step=src.step;
        return *this;
    }

    gpg::Vector3 center{};
    std::vector<gpg::Vector3> points;
    int jumps=0,step=0;
};

inline void ReserveSkirmishPositions(std::vector<SkirmishPositions>& v,std::size_t count) {
    v.reserve(SimVectorCount<36>(count));                                      // 0x941cb0
}

inline auto InsertSkirmishPositions(std::vector<SkirmishPositions>& v,std::size_t index,
                                    std::size_t count,const SkirmishPositions& src) { // 0x941eb0
    if (index>v.size()) throw std::out_of_range("skirmish position index");
    constexpr std::size_t maxCount=0xffffffffu/36;
    if (count>maxCount || v.size()>maxCount-count) throw std::length_error("vector<T> too long");
    auto n=v.size()+count;
    if (!count) return v.begin()+index;
    if (n<=v.capacity()) {
        auto saved=src;
        return v.insert(v.begin()+index,count,saved);
    }
    // Each relocated grid owns a fresh copy of its point array.
    std::vector<SkirmishPositions> next;
    auto growth=v.capacity()+v.capacity()/2;
    ReserveSkirmishPositions(next,growth<=maxCount ? std::max(growth,n):n);
    next.insert(next.end(),v.begin(),v.begin()+index);
    next.insert(next.end(),count,src);
    next.insert(next.end(),v.begin()+index,v.end());
    v.swap(next);
    return v.begin()+index;
}
} // namespace Moho
