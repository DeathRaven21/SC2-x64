#pragma once
#include "GameSort.h"
#include "NavigationAgent.h"
#include <stdexcept>

namespace Moho::detail {
struct LargerSlot {
    bool operator()(const NavigationGroupSlot* a,const NavigationGroupSlot* b) const {
        return a && b && a->mSize>b->mSize;
    }
};

struct ByAgentPosition {
    bool z;
    bool operator()(const NavigationAgent* a,const NavigationAgent* b) const {
        return a && b && (z ? a->mPosition.z<b->mPosition.z : a->mPosition.x<b->mPosition.x);
    }
};

struct BySlotGoal {
    bool z;
    bool operator()(const NavigationGroupSlot* a,const NavigationGroupSlot* b) const {
        return a && b && (z ? a->mGoal.z<b->mGoal.z : a->mGoal.x<b->mGoal.x);
    }
};

// 0xb39b40, 0xb39bc0. Storage scales with the number of pointers, including
// when a spatial query reuses a result buffer left by the previous query.
inline void ExtendAgents(std::vector<NavigationAgent*>& agents,std::size_t n) {
    auto size=agents.size();
    if (n>agents.max_size()-size) throw std::length_error("navigation agent list");
    if (size+n>agents.capacity()) {
        auto grow=std::min(agents.max_size()-size,std::max(size/2,n));
        agents.reserve(size+grow);
    }
    agents.resize(size+n);
}
inline void AppendAgent(std::vector<NavigationAgent*>& agents,NavigationAgent* p) {
    ExtendAgents(agents,1);
    agents.back()=p;
}
} // namespace Moho::detail
