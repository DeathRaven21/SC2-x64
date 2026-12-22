#pragma once
#include "PositionQuery.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Moho {
// 0x858820 uses 32-byte callable slots for its growth and overflow checks.
inline std::size_t NextPositionFilterCapacity(std::size_t capacity) {
    constexpr std::size_t limit=0x7ffffffu;
    if (capacity>=limit) throw std::length_error("vector<T> too long");        // 0x858ad0
    auto growth=capacity+capacity/2;
    return growth>limit ? capacity+1:std::max(growth,capacity+1);
}

inline void InsertPositionFilter(std::vector<PositionQuery::Predicate>& filters,
                                 std::size_t index,const PositionQuery::Predicate& predicate) {
    if (filters.size()<filters.capacity()) {
        filters.insert(filters.begin()+index,predicate);
        return;
    }
    // The source may be one of the filters. The original constructs the
    // inserted predicate first and copies both ranges before releasing either.
    std::vector<PositionQuery::Predicate> next;
    next.reserve(NextPositionFilterCapacity(filters.size()));                  // 0x8596d0
    auto copy=predicate;
    auto middle=filters.begin()+index;
    next.insert(next.end(),filters.begin(),middle);
    next.push_back(std::move(copy));
    next.insert(next.end(),middle,filters.end());
    filters.swap(next);
}
} // namespace Moho
