// gpg 2D bit array: literal 64-bit port of exe 0xb5a700 .. 0xb5aa70. The class has no RTTI name; "BitArray2D" and
// the member names are descriptive. Rows are padded to whole 32-bit words.
#pragma once
#include <cstdint>

namespace gpg {

class BitArray2D {               // 0x14 bytes in the original
public:
    BitArray2D() {}                                      // 0xb5a770 (ecx = this)
    BitArray2D(int width, int height) { Resize(width, height); }   // 0xb5a790 (eax = this, ecx = width, stack = height)
    BitArray2D(const BitArray2D& other);                 // 0xb5a7c0 (eax = this, edi = &other)
    ~BitArray2D();                                       // 0xb5a800 (ecx = this)
    BitArray2D& operator=(const BitArray2D&) = delete;
    // 0xb5a810 (esi = this, stack = width, height): new size, all bits clear.
    void Resize(int width, int height);
    // 0xb5a710 / 0xb5a740 (edx = this, ecx = x, stack = y): one bit; no range check.
    void Set(unsigned x, int y) { mBits[mStride * static_cast<unsigned>(y) + (x >> 5)] |= 1u << (x & 31); }
    void Clear(unsigned x, int y) { mBits[mStride * static_cast<unsigned>(y) + (x >> 5)] &= ~(1u << (x & 31)); }
    // 0xb5a880 (edi = this, eax = x, edx = y, stack = w, h, value): sets or clears a rectangle, clipped to the array.
    void FillRect(int x, int y, int w, int h, bool value);
    // 0xb5a920 (stack = this, x, h; eax = y, ecx = w): true when any bit of the rectangle is set. A non-empty
    // rectangle that leaves the array counts as set, and so does one that only touches the right or bottom edge
    // (the test is x + w >= width).
    bool AnyInRect(int x, int y, int w, int h) const;
    // 0xb5a9f0 (edi = this, stack = &x, &y, cursor or null): looks for a word with a set bit, starting at word
    // *cursor (0 when that is out of range) and wrapping around; reports its lowest set bit and stores the word
    // index back into *cursor.
    bool FindSetBit(int* x, int* y, unsigned* cursor) const;

    uint32_t* mBits = nullptr;   // +0
    unsigned mWords = 0;         // +4
    int mWidth = 0;              // +8
    int mHeight = 0;             // +0xc
    unsigned mStride = 0;        // +0x10: words per row
};

} // namespace gpg
