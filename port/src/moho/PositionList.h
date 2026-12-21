#pragma once
#include "gpg/Geometry.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace Moho {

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
    for (auto it=relocating ? points.begin() : result;it!=points.end();++it) {
        it->x=gpg::LoadX87(it->x);
        it->y=gpg::LoadX87(it->y);
        it->z=gpg::LoadX87(it->z);
    }
    return result;
}

} // namespace Moho
