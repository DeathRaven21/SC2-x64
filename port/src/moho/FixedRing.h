// Fixed-capacity ring buffer, as instantiated for Moho::IdPool (T = BVIntSet, N = 100) at exe 0x403ac0 .. 0x404430.
// 32-bit layout: T items[N] (raw storage), then int head, int tail (for IdPool: +0xc80 and +0xc84 from the ring).
// One slot always stays free: the ring is full with N - 1 items.
// The original name of this template is not known (no RTTI, no strings); the behaviour is transcribed.
#pragma once
#include <new>

namespace Moho {

template <class T, int N>
class FixedRing {
public:
    struct Iterator {                                                           // 0x404400 / 0x404430 (ctor)
        FixedRing* mRing; int mIndex;
        T& operator*() const { return mRing->Item(mIndex); }                    // 0x4043c0
        Iterator& operator++() { mIndex = (mIndex + 1) % N; return *this; }     // 0x4043d0, 0x404410
        bool operator!=(const Iterator& o) const { return mIndex != o.mIndex; } // 0x4043f0
    };

    FixedRing() : mHead(0), mTail(0) {}                                         // 0x403ac0
    ~FixedRing() { clear(); }
    FixedRing(const FixedRing& src) : FixedRing() { *this=src; }                // 0x76f9f0
    FixedRing& operator=(const FixedRing& src) {                                // 0x770630
        if (this!=&src) {
            clear();
            // Copy live items in logical order, even when the ring wrapped.
            for (int i=src.mHead;i!=src.mTail;i=(i+1)%N) push_back(src.Item(i));
        }
        return *this;
    }

    bool empty() const { return mHead == mTail; }                               // 0x403d60
    bool full() const { return (mTail + 1) % N == mHead; }                      // 0x403ae0
    T& front() { return Item(mHead); }                                          // 0x403b00
    T& back() { return Item((mTail + (N - 1)) % N); }                           // 0x403b10
    Iterator begin() { return Iterator{this, mHead}; }                          // 0x4043a0
    Iterator end() { return Iterator{this, mTail}; }                            // 0x4043b0

    void push_back(const T& v) {                                                // 0x403b30 (esi = ring, ecx = &v)
        new (static_cast<void*>(&Item(mTail))) T(v);
        mTail = (mTail + 1) % N;
    }
    void pop_front() {                                                          // 0x403ba0 (edi = ring)
        Item(mHead).~T();
        mHead = (mHead + 1) % N;
    }
    void clear() {                                                              // 0x403cb0 (edi = ring), thunk 0x403ad0
        if (mHead != mTail) {
            do {
                Item(mHead).~T();
                mHead = (mHead + 1) % N;
            } while (mHead != mTail);
        }
        mHead = 0;
        mTail = 0;
    }

    T& Item(int i) { return *reinterpret_cast<T*>(mStorage + static_cast<size_t>(i) * sizeof(T)); }

    const T& Item(int i) const { return *reinterpret_cast<const T*>(mStorage + static_cast<size_t>(i) * sizeof(T)); }

    alignas(T) unsigned char mStorage[sizeof(T) * N];
    int mHead;
    int mTail;
};

} // namespace Moho
