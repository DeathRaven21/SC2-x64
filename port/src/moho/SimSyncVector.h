#pragma once
#include "SimulationControl.h"
#include "SimVectorCount.h"
#include <algorithm>

namespace Moho {
// The original discrepancy record has two four-word values, a beat and
// a sender. The 40-byte stride also sets its maximum vector length.
inline auto InsertSyncDiscrepancy(std::vector<SimSyncDiscrepancy>& v,std::size_t index,
                                  const SimSyncDiscrepancy& value) {          // 0x881990, 0x883760
    if (index>v.size()) throw std::out_of_range("sync discrepancy index");
    const auto n=SimVectorCount<40>(v.size()+1);
    const auto saved=value;                                                   // may refer to a shifted slot
    if (n>v.capacity()) {
        const auto growth=v.capacity()+v.capacity()/2;
        v.reserve(growth<=0xffffffffu/40 ? std::max(growth,n):n);
    }
    return v.insert(v.begin()+index,saved);
}

inline void AppendSyncDiscrepancy(std::vector<SimSyncDiscrepancy>& v,
                                  const SimSyncDiscrepancy& value) {          // 0x87f900
    if (v.size()<v.capacity()) v.push_back(value);
    else InsertSyncDiscrepancy(v,v.size(),value);
}
} // namespace Moho
