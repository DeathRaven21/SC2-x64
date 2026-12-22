#pragma once
#include "STIStates.h"
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
struct DockPlatform {
    EntId id;
    float distanceSquared;
    unsigned slots;
};
static_assert(sizeof(DockPlatform)==12);
using DockPlatforms=std::vector<DockPlatform>;

// Copy the candidate before growing or shifting the vector. The supplied
// entry can be one of the candidates already in the list.
inline auto InsertDockPlatform(DockPlatforms& list,std::size_t index,DockPlatform candidate) { // 0xa481e0
    if (index>list.size()) throw std::out_of_range("dock insertion");
    if (list.size()==list.capacity())
        list.reserve(SimVectorAppendCapacity<12>(list.capacity()));
    return list.insert(list.begin()+index,candidate);
}

inline void AppendDockPlatform(DockPlatforms& list,const DockPlatform& candidate) { // 0xa47460
    InsertDockPlatform(list,list.size(),candidate);
}
} // namespace Moho
