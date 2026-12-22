#include "DynamicLightPool.h"

namespace Moho {
DynamicLightStorage::DynamicLightStorage() {
    InsertLightRecord<12>(slots,0,Slot{});                                    // 0x9d5930, 0x9d6080
}

unsigned DynamicLightStorage::Allocate(void* data) {
    unsigned id;
    if (free.empty()) {                                                       // 0x9d5f90
        id=unsigned(slots.size());
        InsertLightRecord<12>(slots,id,Slot{});
    } else {
        id=free.front();
        index.erase(index.find(id));
        free.pop_front();
    }
    auto& head=slots.front();
    slots[id]={data,0,head.next};
    slots[head.next].prev=id;
    head.next=id;
    return id;
}

bool DynamicLightStorage::Active(unsigned id) const {
    return id && id<slots.size() && index.find(id)==index.end();               // 0x9d58a0
}

void DynamicLightStorage::Release(unsigned id) {
    if (!Active(id)) return;
    CheckFreeCount(free.size());
    CheckIndexCount(index.size());
    auto where=free.insert(free.end(),id);
    try { index[id]=where; }                                                 // 0x9d5e50
    catch (...) { free.erase(where); throw; }
    auto& slot=slots[id];
    slots[slot.prev].next=slot.next;
    slots[slot.next].prev=slot.prev;
    slot.data=nullptr;
}

DynamicLightPool::DynamicLightPool()=default;

DynamicLightPool& DynamicLightPool::Get() {
    static DynamicLightPool pool;
    return pool;
}

unsigned DynamicLightPool::Allocate() {
    std::lock_guard lock(mMutex);
    return mData.Allocate(nullptr);
}

bool DynamicLightPool::Active(unsigned id) const {
    std::lock_guard lock(mMutex);
    return mData.Active(id);
}

std::vector<unsigned> DynamicLightPool::ActiveIds() const {
    std::lock_guard lock(mMutex);
    std::vector<unsigned> result;
    for (auto id=mData.slots.front().prev;id;id=mData.slots[id].prev)
        result.push_back(id);
    return result;
}

void DynamicLightPool::Release(unsigned id) {
    std::lock_guard lock(mMutex);
    mData.Release(id);
}

void DynamicLightPool::Clear() {
    std::lock_guard lock(mMutex);
    while (auto id=mData.slots[0].prev) mData.Release(id);
}
} // namespace Moho