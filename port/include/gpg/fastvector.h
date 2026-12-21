// gpg::fastvector<T> / gpg::fastvector_n<T, N>: literal 64-bit port of the template as instantiated for unsigned int
// at the very top of the original exe (0x401e20 .. 0x403190). Every function names the original address(es) it was
// transcribed from; identical copies the compiler emitted several times are listed together.
//
// Layout in the 32-bit exe: { T* start; T* end; T* capacity; T* original; } = 0x10 bytes (RFastVectorType<unsigned
// int>::Init, 0x401f70, registers size 0x10), followed in fastvector_n by T inline[N].
// `original` is the buffer the vector was bound to at construction (the inline array). While the elements live on
// the heap, the exe keeps the inline buffer's capacity pointer in the first bytes OF that buffer
// (0x402980: *(T**)original = capacity) and restores it when storage is reset (0x402e60).
// The 64-bit pointer needs eight physical bytes, including for fastvector_n<SSTIEntityAttachInfo,1>
// (0x609c10). Round up the array storage while retaining the original logical capacity of N.
// Only trivially copyable elements use this storage. Typed new[] creates the heap slots before assignment.
#pragma once
#include <cstddef>
#include <cstring>
#include <new>
#include <type_traits>

namespace gpg {

template <class T>
class fastvector {
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>);
public:
    T* mStart;
    T* mEnd;
    T* mCapacity;
    T* mOriginal;

    // 0x402030, 0x403180: element count
    size_t size() const { return static_cast<size_t>(mEnd - mStart); }
    // 0x402970: capacity in elements
    size_t capacity() const { return static_cast<size_t>(mCapacity - mStart); }
    // 0x4030a0: empty()
    bool empty() const { return mStart == mEnd; }
    // 0x402c50, 0x4030b0, 0x402930: begin();  0x402c40, 0x402ca0: end()
    T* begin() { return mStart; }
    T* end() { return mEnd; }
    const T* begin() const { return mStart; }
    const T* end() const { return mEnd; }
    // 0x403170, 0x4031b0: &start[i]
    T& operator[](size_t i) { return mStart[i]; }
    const T& operator[](size_t i) const { return mStart[i]; }

    // 0x402e20: bind to an external buffer of n elements (start = end = original = buf, capacity = buf + n)
    void InitBuffer(T* buf, size_t n) {
        mStart = buf; mEnd = buf; mCapacity = buf + n; mOriginal = buf;
    }

    // 0x402e60, 0x402e90, 0x403140 (and inlined in 0x401560, 0x4017c0, 0x402df0):
    // drop all elements; if they were on the heap, free it and go back to the original buffer.
    void ResetStorage() {
        if (mStart == mOriginal) { mEnd = mStart; return; }
        delete[] mStart;                                                // FUN_00efe003
        mStart = mOriginal;
        std::memcpy(&mCapacity, static_cast<const void*>(mOriginal), sizeof mCapacity);
        mEnd = mStart;
    }

    // 0x402980 (eax = newCap, edi = pos, ecx = first, stack = this, last):
    // reallocate to exactly newCap elements, placing [first, last) at pos. The copy loops are the exe's
    // element-wise placement copies (0x402a40 is the same loop out of line).
    void GrowInsert(size_t newCap, T* pos, const T* first, const T* last) {
        T* buf = new T[newCap];                                        // FUN_00efa0e2
        T* p = buf;
        for (T* q = mStart; q != pos; ++q, ++p) *p = *q;
        for (const T* q = first; q != last; ++q, ++p) *p = *q;
        for (T* q = pos; q != mEnd; ++q, ++p) *p = *q;
        if (mStart == mOriginal) std::memcpy(static_cast<void*>(mOriginal), &mCapacity, sizeof mCapacity);
        else delete[] mStart;
        mEnd = p; mStart = buf; mCapacity = buf + newCap;
    }

    // 0x402c60 (esi = first, edx = last, stack = this): erase [first, last)
    void EraseRange(T* first, T* last) {
        if (first != last) {
            ptrdiff_t n = mEnd - last;
            if (n > 0) memmove(first, last, static_cast<size_t>(n) * sizeof(T));
            mEnd = first + n;
        }
    }

    // 0x402ac0 (eax = this, stack = pos, first, last): insert [first, last) at pos.
    // Growth policy as in the exe: new capacity = max(size + n, 2 * capacity).
    // The in-place branch produces the same element order as the exe's (it is an ordinary range insert); its
    // internal copy order is not reproduced instruction for instruction.
    void InsertRange(T* pos, const T* first, const T* last) {
        size_t n = static_cast<size_t>(last - first);
        size_t newSize = size() + n, cap = capacity();
        if (newSize > cap) {
            size_t newCap = cap * 2;
            if (newSize >= newCap) newCap = newSize;
            GrowInsert(newCap, pos, first, last);
            return;
        }
        size_t tail = static_cast<size_t>(mEnd - pos);
        if (tail > 0) memmove(pos + n, pos, tail * sizeof(T));
        for (size_t i = 0; i < n; i++) pos[i] = first[i];
        mEnd += n;
    }

    // 0x48f270 (Vector4), 0x48fda0 (Plane): only grow, preserving size and element order.
    void reserve(size_t n) {
        if (n > capacity()) GrowInsert(n, mStart, mStart, mStart);
    }

    // 0x401e20 (esi = this, stack = n, &fill), wrapper 0x402040 (fill = 0):
    // shrinking only moves `end`; growing reallocates to EXACTLY n elements (no geometric growth) and appends fill.
    void resize(size_t n, const T& fill) {
        size_t sz = size();
        if (n < sz) {
            mEnd = mStart + n;
        } else if (n > sz) {
            reserve(n);
            T* stop = mStart + n;
            while (mEnd != stop) { *mEnd = fill; ++mEnd; }
        }
    }

    // 0x402cb0 (stack = this, &other), wrapper 0x402d70: copy assignment.
    // A larger source grows the capacity to exactly other.size().
    fastvector& operator=(const fastvector& o) {
        if (this != &o) {
            size_t mine = size(), theirs = o.size();
            if (mine < theirs) {
                reserve(theirs);
                const T* mid = o.mStart + mine;
                if (mine > 0) memmove(mStart, o.mStart, mine * sizeof(T));
                InsertRange(mEnd, mid, o.mEnd);
            } else {
                if (theirs > 0) memmove(mStart, o.mStart, theirs * sizeof(T));
                EraseRange(mStart + theirs, mEnd);
            }
        }
        return *this;
    }

protected:
    fastvector() = default;
    fastvector(const fastvector&) = delete;      // the exe only ever copy-constructs the fastvector_n forms
};

template <class T, size_t N>
class fastvector_n : public fastvector<T> {
    static_assert(N > 0);
    static constexpr size_t pointerSlots = (sizeof(T*) + sizeof(T) - 1) / sizeof(T);
public:
    T mInline[N < pointerSlots ? pointerSlots : N];

    // 0x402e40 (N = 2): empty vector over the inline buffer
    fastvector_n() { this->InitBuffer(mInline, N); }
    // 0x402d80 (edx = &other, stack = this): inline buffer, then operator=
    fastvector_n(const fastvector_n& o) : fastvector<T>() { this->InitBuffer(mInline, N); fastvector<T>::operator=(o); }
    fastvector_n& operator=(const fastvector_n& o) { fastvector<T>::operator=(o); return *this; }
    // (destructor body as inlined at the end of every BVIntSet temporary's scope: free the heap block if any)
    ~fastvector_n() { if (this->mStart != this->mOriginal) delete[] this->mStart; }
};

} // namespace gpg
