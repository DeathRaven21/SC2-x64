#pragma once
#include "UIScene.h"
#include "SimVectorCount.h"
#include <utility>

namespace Moho::ui {
inline void CheckEventCount(std::size_t size) {
    if (size>=0xffffffffu/20-1) throw std::length_error("map/set<T> too long");   // 0xb12a60
}

// A source action may refer to another entry in the vector being grown.
inline void InsertAction(std::vector<Action>& actions,std::size_t index,Action value) { // 0xb13520
    if (actions.size()==actions.capacity())
        actions.reserve(SimVectorAppendCapacity<56>(actions.size()));
    actions.insert(actions.begin()+index,std::move(value));
}
} // namespace Moho::ui