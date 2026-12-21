#pragma once
#include <utility>

namespace Moho {

// Moho::CountedObject at 0x133bcb4 uses an ordinary (non-atomic) count.
// Graphics resources sharing a Boost control block use std::shared_ptr.
class CountedObject {
public:
    virtual ~CountedObject() = default; // 0x4290e0, 0x429200
    void AddRef() { ++mRefCount; }     // 0x429110
    void Release() {                   // 0x429100
        if (--mRefCount == 0) delete this;
    }
    int mRefCount = 0;                 // x86 +0x04, 0x429210
};

template<class T> class CountedPtr {
public:
    CountedPtr() = default;
    explicit CountedPtr(T* p) : mPtr(p) { if (p) p->AddRef(); }
    CountedPtr(const CountedPtr& from) : CountedPtr(from.mPtr) {}
    CountedPtr(CountedPtr&& from) noexcept : mPtr(std::exchange(from.mPtr, nullptr)) {}
    CountedPtr& operator=(CountedPtr from) noexcept {
        std::swap(mPtr, from.mPtr);
        return *this;
    }
    ~CountedPtr() { if (mPtr) mPtr->Release(); } // 0x427860
    void reset(T* p = nullptr) { *this = CountedPtr(p); }
    T* get() const { return mPtr; }
    T* operator->() const { return mPtr; }
    T& operator*() const { return *mPtr; }
    explicit operator bool() const { return mPtr != nullptr; }

private:
    T* mPtr = nullptr;
};

} // namespace Moho
