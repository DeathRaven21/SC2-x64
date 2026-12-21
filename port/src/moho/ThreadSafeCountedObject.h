#pragma once
#include <atomic>

namespace Moho {

// Size 8 in the original (0x403540). The vtable at 0x134572c has just the
// deleting destructor. The constructor at 0x4bd8a0 clears the word at +4.
class ThreadSafeCountedObject {
public:
    virtual ~ThreadSafeCountedObject() = default; // 0x4bd870, 0x4bd890
    void AddRef() { ++mRefCount; }               // 0x73ba20
    void Release() { if (--mRefCount==0) delete this; }
    std::atomic<int> mRefCount{0};
};

} // namespace Moho
