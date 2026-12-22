#pragma once
#include <mutex>
#include "DynamicLightStorage.h"

namespace Moho {
namespace draw { class SceneLights; }

// ID table at 0x18ed40c. The renderer owns any light data associated with
// an allocated slot. Slot zero links the oldest and newest live slots.
class DynamicLightPool {
public:
    DynamicLightPool();                                                       // 0x9d5370
    DynamicLightPool(const DynamicLightPool&)=delete;
    DynamicLightPool& operator=(const DynamicLightPool&)=delete;
    static DynamicLightPool& Get();                                           // 0x18ed408
    unsigned Allocate();                                                      // 0x9d3f40
    void Release(unsigned id);                                                // 0x9d54d0
    bool Active(unsigned id) const;                                           // 0x9d5540
    std::vector<unsigned> ActiveIds() const;                                 // oldest to newest
    void Clear();
private:
    friend class draw::SceneLights;
    DynamicLightStorage mData;
    mutable std::recursive_mutex mMutex;
};
} // namespace Moho
