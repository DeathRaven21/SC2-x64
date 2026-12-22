#pragma once
#include "DynamicLightStorage.h"
#include "NavigationAgent.h"

namespace Moho {
// The optional point handles following the spatial buckets use the same
// three-word record, free queue and ordered membership index as lights.
// Each handle borrows a link. Its owning index removes the link separately.
struct NavigationIndexHandles {
    DynamicLightStorage storage;
    unsigned Add(NavigationLink& link) {                                    // 0xb59630, 0xb597e0
        return storage.Allocate(&link);
    }
    void Remove(unsigned id) { storage.Release(id); }                        // 0xb59660
    NavigationLink* Find(unsigned id) const {
        return storage.Active(id)?static_cast<NavigationLink*>(storage.slots[id].data):nullptr;
    }
};
} // namespace Moho
