#include "DynamicLightPool.h"
#include <mutex>

namespace Moho {
DynamicLightPool::DynamicLightPool() : mSlots(1) {}

DynamicLightPool& DynamicLightPool::Get() {
    static DynamicLightPool pool;
    return pool;
}

unsigned DynamicLightPool::Allocate() {
    std::lock_guard lock(mMutex);
    unsigned id;
    if (mFree.empty()) {                                                       // 0x9d5f90
        id=unsigned(mSlots.size());
        mSlots.emplace_back();
    } else {
        id=mFree.front();
        mFree.pop_front();
    }
    auto& head=mSlots.front();
    mSlots[id]={true,0,head.next};
    mSlots[head.next].prev=id;
    head.next=id;
    return id;
}

bool DynamicLightPool::Active(unsigned id) const {
    std::lock_guard lock(mMutex);
    return id<mSlots.size() && mSlots[id].active;
}

std::vector<unsigned> DynamicLightPool::ActiveIds() const {
    std::lock_guard lock(mMutex);
    std::vector<unsigned> result;
    for (auto id=mSlots.front().prev;id;id=mSlots[id].prev)
        result.push_back(id);
    return result;
}

void DynamicLightPool::ReleaseLocked(unsigned id) {
    auto& slot=mSlots[id];
    mFree.push_back(id);
    mSlots[slot.prev].next=slot.next;
    mSlots[slot.next].prev=slot.prev;
    slot.active=false;
}

void DynamicLightPool::Release(unsigned id) {
    std::lock_guard lock(mMutex);
    if (id<mSlots.size() && mSlots[id].active) ReleaseLocked(id);
}

void DynamicLightPool::Clear() {
    std::lock_guard lock(mMutex);
    while (auto id=mSlots[0].prev) ReleaseLocked(id);
}
} // namespace Moho
