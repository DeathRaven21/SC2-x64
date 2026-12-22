#pragma once
#include "ArmyVariableData.h"
#include "RangeExtractor.h"
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
struct RangeRings {
    std::vector<RangeRing> values;                                            // 0x9f31f0
    void Clear() { values.clear(); }                                          // 0x9f32a0

    // Value copies must survive insertion of an element from the same list.
    void Insert(std::size_t at,RangeRing ring) {                               // 0x9f4d30
        if (at>values.size()) throw std::out_of_range("range ring index");
        if (values.size()==values.capacity())
            values.reserve(SimVectorAppendCapacity<16>(values.size()));         // 0x9f4f50, 0x9f6410
        values.insert(values.begin()+at,ring);
    }
    void Add(const RangeRing& ring) {                                          // 0x9f3240
        if (values.size()==values.capacity()) Insert(values.size(),ring);
        else values.push_back(ring);
    }

    void NoRush(const IArmy* focus) {                                          // 0x9f21c0
        Clear();
        if (!focus || focus->mVariable.mUnknown16C<=0) return;
        const auto& army=focus->mVariable;
        Add({army.mPoint164.x+army.mPoint174.x,army.mPoint164.y+army.mPoint174.y,
             0,army.mUnknown170});
    }
};
} // namespace Moho