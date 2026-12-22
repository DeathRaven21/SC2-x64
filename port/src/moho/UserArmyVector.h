#pragma once
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
class UserArmy;

// Session +0x404 owns the pointer array. The army objects remain with
// the player frame. The x86 allocator counts slots as four bytes each.
inline std::vector<UserArmy*> UserArmySlots(std::size_t count,UserArmy* initial=nullptr) {
    return std::vector<UserArmy*>(SimVectorCount<4>(count),initial);            // 0xa90ef0
}
} // namespace Moho
