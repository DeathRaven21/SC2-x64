#pragma once
#include "UserOrder.h"
#include <algorithm>
#include <vector>

namespace Moho {

// Period (avatars.lua) and the HUD button keep independent cursors in
// the same list. An address-ordered selection can reverse the starting
// engineers across launches. Factory and gantry cycles keep their own order.
inline std::vector<UserUnit*> LiveIdleBuilders(const UserSelection& members,bool engineers) {
    std::vector<UserUnit*> live;
    live.reserve(members.size());
    for (auto& member:members)
        if (auto* unit=dynamic_cast<UserUnit*>(member.second.Get())) live.push_back(unit);
    if (engineers)
        std::sort(live.begin(),live.end(),[](const auto* a,const auto* b) {
            return a->mId.value<b->mId.value;
        });
    return live;
}
} // namespace Moho
