#pragma once
#include "SimVectorCount.h"
#include <algorithm>
#include <vector>

namespace Moho {
using AiConditionIds=std::vector<unsigned>;
using AiConditionGroups=std::vector<AiConditionIds>;

// Each original row spans 16 bytes. Reserve and insertion relocate row
// storage by swap (0x498450) so spare ID capacity travels with the row.
inline void ReserveConditionGroups(AiConditionGroups& groups,std::size_t count) { // 0x94a710
    groups.reserve(SimVectorCount<16>(count));
}

inline void InsertConditionGroups(AiConditionGroups& groups,std::size_t at,
                                  std::size_t count,const AiConditionIds& ids) { // 0x94a8e0
    if (at>groups.size()) throw std::out_of_range("condition group index");
    if (!count) return;
    constexpr std::size_t limit=0x0fffffffu;
    if (count>limit || groups.size()>limit-count) throw std::length_error("vector<T> too long");
    const auto n=groups.size()+count;
    if (n>groups.capacity()) {
        const auto growth=groups.capacity()+groups.capacity()/2;
        // Make the new rows before relocating any possible alias of ids.
        AiConditionGroups next;
        next.reserve(growth<=limit ? std::max(n,growth):n);
        next.resize(at);
        next.insert(next.end(),count,ids);
        next.resize(n);
        for (std::size_t i=0;i<groups.size();++i)
            groups[i].swap(next[i<at?i:i+count]);
        groups.swap(next);
    } else {
        groups.insert(groups.begin()+at,count,ids);
    }
}

// Erasure copies into occupied slots, keeping each destination's capacity.
inline void EraseConditionGroups(AiConditionGroups& groups,std::size_t first,
                                 std::size_t last) {                             // 0x94b1c0
    if (first>last || last>groups.size()) throw std::out_of_range("condition group range");
    if (first==last) return;
    std::copy(groups.begin()+last,groups.end(),groups.begin()+first);
    groups.resize(groups.size()-(last-first));
}
} // namespace Moho
