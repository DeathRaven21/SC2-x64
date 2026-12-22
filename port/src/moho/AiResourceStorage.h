#pragma once
#include "AiSkirmishResourceManager.h"
#include "GameSort.h"
#include "SimVectorCount.h"
#include <deque>
#include <vector>

namespace Moho::resource {
using Keys=std::vector<ESkirmishResourceType>;

inline void Insert(Keys& keys,std::size_t index,ESkirmishResourceType key) {  // 0x959c40
    if (keys.size()==keys.capacity()) keys.reserve(SimVectorAppendCapacity<4>(keys.size()));
    keys.insert(keys.begin()+index,key);
}

inline void Sort(Keys& keys,const AiResourceTypeManager& budget,int depth) { // 0x95c220
    GameSort(keys.begin(),keys.end(),depth,[&](auto a,auto b) { return budget.MoreStored(a,b); });
}

// Prune appends to an initially empty deque. Each x86 block held four
// entity IDs. Reaching the last block requires growing the pointer map.
inline void CheckPendingSize(std::size_t old) {
    if (old>=4u*(0x0fffffffu-1u)) throw std::length_error("deque<T> too long"); // 0x959fb0, 0x95b1e0
}
inline void Append(std::deque<EntId>& pending,EntId id) {
    CheckPendingSize(pending.size());
    pending.push_back(id);                                                    // 0x958bf0
}
} // namespace Moho::resource
