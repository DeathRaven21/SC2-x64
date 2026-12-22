#pragma once
#include "NavigationRegistry.h"
#include <deque>

namespace Moho { struct NavigationWave; }
namespace Moho::detail {
// 0xb52630. The idle pool stores pointers to separately owned waves.
inline void InsertIdleWave(std::vector<NavigationWave*>& waves,std::size_t at,NavigationWave* wave) {
    if (at>waves.size()) throw std::out_of_range("idle wave insertion");
    if (waves.size()==waves.capacity()) waves.reserve(SimVectorAppendCapacity<4>(waves.size()));
    waves.insert(waves.begin()+at,wave);
}

// Both route and solver IDs start at one. Claiming an explicit ID takes
// it out of the middle of the free list without reordering the others.
template<class T>
bool ClaimPathSlot(std::vector<T>& slots,std::deque<unsigned>& freed,unsigned id) {
    if (!id) return false;
    if (id<slots.size()) {
        auto found=std::find(freed.begin(),freed.end(),id);
        if (found==freed.end()) return false;
        freed.erase(found);
        return true;
    }
    // The executable only appends one record. For a sparse diagnostic
    // file, materialize the missing slots before linking the requested ID.
    if (id>slots.size()) {
        auto first=unsigned(slots.size());
        slots.resize(SimVectorCount<12>(id));
        for (;first<id;++first) freed.push_back(first);
    }
    InsertNavigationRecord(slots,id,T{});
    return true;
}

template<class T>
void ResetPathSlots(std::vector<T>& slots,std::deque<unsigned>& freed) {
    slots.clear();
    freed.clear();
    InitializeNavigationStorage(slots);
}
} // namespace Moho::detail
