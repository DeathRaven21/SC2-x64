#pragma once
#include "gpg/Geometry.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace Moho {

inline gpg::Vector3 LoadPosition(const gpg::Vector3& p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}

// 0x857c90, 0x85a0c0. Assignment and construction convert every
// component through x87. A vector assigned to itself returns immediately.
inline void AssignPositions(std::vector<gpg::Vector3>& dst,const std::vector<gpg::Vector3>& src) {
    if (&dst==&src) return;
    if (src.size()>0x15555555u) throw std::length_error("vector<T> too long");
    dst=src;
    for (auto& p:dst) p=LoadPosition(p);
}

// The 0x691710 insert returns an iterator into the possibly relocated vector.
// At 0x691820 the original copies the fill value before moving any element.
inline auto InsertPositions(std::vector<gpg::Vector3>& points,std::size_t index,
                            std::size_t count,const gpg::Vector3& value) {
    constexpr std::size_t limit=0x15555555u;
    if (!count) return points.begin()+index;
    if (points.size()>limit || count>limit-points.size())
        throw std::length_error("vector<T> too long");                        // 0x691ab0

    const auto fill=value;
    const auto needed=points.size()+count,cap=points.capacity();
    const bool relocating=needed>cap;
    if (relocating) {
        auto grow=cap+cap/2;
        points.reserve(grow>limit ? needed : std::max(grow,needed));
    }
    auto result=points.insert(points.begin()+index,count,fill);
    // 0x6917d0, 0x692080, 0x6920b0 and 0x6920e0 use FLD/FSTP for
    // the filled and moved components, including the prefix on reallocation.
    for (auto it=relocating ? points.begin() : result;it!=points.end();++it) *it=LoadPosition(*it);
    return result;
}

} // namespace Moho
