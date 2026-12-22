#pragma once
#include "NavigationSlotVector.h"
#include <algorithm>
#include <type_traits>
#include <utility>

namespace Moho::detail {
// 0xb44260, 0xb445b0. The x86 tables store a pointer and two link indices.
// The native representation owns agents and shares groups while storing
// their index order separately. Save the input handle before reallocating.
template<class T>
void InsertNavigationRecord(std::vector<T>& slots,std::size_t at,T value) {
    auto n=slots.size();
    if (at>n) throw std::out_of_range("navigation table insertion");
    if (n==slots.capacity()) slots.reserve(SimVectorAppendCapacity<12>(n));
    slots.insert(slots.begin()+at,std::move(value));
}

// 0xb43070, 0xb437c0. Slot zero can be initialized only on an empty table.
template<class T>
bool InitializeNavigationStorage(std::vector<T>& slots,T sentinel={}) {
    if (!slots.empty()) return false;
    InsertNavigationRecord(slots,0,std::move(sentinel));
    return true;
}

// The first slot is the list sentinel. Recycling an index does not change
// insertion order. A new agent always goes at the tail of the active list.
template<class T>
unsigned RegisterNavigationEntry(std::vector<T>& slots,std::deque<unsigned>& freed,
                std::vector<unsigned>& order,T item) {
    unsigned id=unsigned(slots.size());
    if (freed.empty()) {
        if constexpr (std::is_same_v<T,NavigationGroupSlot>)
            InsertNavigationSlot(slots,id,item);
        else InsertNavigationRecord(slots,id,std::move(item));
    } else {
        id=freed.front();freed.pop_front();
        if constexpr (std::is_same_v<T,NavigationGroupSlot>)
            CopyNavigationSlot(slots[id],item);
        else slots[id]=std::move(item);
    }
    order.push_back(id);
    return id;
}

inline void RetireNavigationEntry(std::vector<unsigned>& order,std::deque<unsigned>& freed,unsigned id) {
    auto p=std::find(order.begin(),order.end(),id);
    if (p!=order.end()) {
        order.erase(p);
        freed.push_back(id);
    }
}
} // namespace Moho::detail
