#pragma once
#include "StrategicView.h"
#include "SimVectorCount.h"

namespace Moho {
// The scene owns each marker pair independently, keyed by the ID. Growing
// this vector copies only membership and the clump's control state.
using StrategicClumpList=std::vector<StrategicClump>;

inline auto InsertStrategicClump(StrategicClumpList& rows,std::size_t index,
                                const StrategicClump& source) {               // 0xc18180, 0xc18360
    if (index>rows.size()) throw std::out_of_range("strategic clump position");
    SimVectorCount<64>(rows.size()+1);
    if (index==rows.size() && index<rows.capacity()) {
        rows.push_back(source);
        return rows.end()-1;
    }
    // InsertWeakRecords initializes new slots before assigning into them.
    // Prune just the records whose PC path traverses live copy iterators.
    source.Prune();
    if (rows.size()==rows.capacity()) {
        for (const auto& group:rows) group.Prune();
    } else rows.back().Prune();
    return InsertWeakRecords<0x3ffffffu>(rows,index,1,source);
}

inline auto EraseStrategicClumps(StrategicClumpList& rows,StrategicClumpList::iterator first,
                                StrategicClumpList::iterator last) {         // 0xc181c0
    if (first!=last) {
        const auto index=first-rows.begin();
        auto end=std::copy(last,rows.end(),first);                             // 0xc18820
        rows.erase(end,rows.end());
        return rows.begin()+index;
    }
    return first;
}
} // namespace Moho
