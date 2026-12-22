#pragma once
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
class UserUnit;

// The creation list borrows the units owned by the player frame. Its x86
// limit counts four-byte slots even on a host with wider pointers.
inline void ReserveUserUnits(std::vector<UserUnit*>& units,std::size_t count) {
    units.reserve(SimVectorCount<4>(count));                                   // 0xa901d0
}

inline auto InsertUserUnit(std::vector<UserUnit*>& units,std::size_t position,UserUnit* unit) {
    if (position>units.size()) throw std::out_of_range("user unit insertion");
    if (units.size()==units.capacity()) units.reserve(SimVectorAppendCapacity<4>(units.size()));
    return units.insert(units.begin()+position,unit);                          // 0xa91e40
}
} // namespace Moho
