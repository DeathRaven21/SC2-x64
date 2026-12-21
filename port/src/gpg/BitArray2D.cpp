// gpg 2D bit array: literal 64-bit port. See include/gpg/BitArray2D.h.
#include "gpg/BitArray2D.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace gpg {

BitArray2D::BitArray2D(const BitArray2D& other) {
    Resize(other.mWidth, other.mHeight);
    if (mWords) memcpy(mBits, other.mBits, static_cast<size_t>(mWords) * 4);
}

BitArray2D::~BitArray2D() { free(mBits); }

void BitArray2D::Resize(int width, int height) {
    unsigned stride = (static_cast<unsigned>(width) + 31) >> 5;
    unsigned words = stride * static_cast<unsigned>(height);
    uint32_t* bits = static_cast<uint32_t*>(malloc(words ? static_cast<size_t>(words) * 4 : 1));
    if (!bits) throw std::bad_alloc(); // 0xefe00e throws on allocation failure
    free(mBits);
    mBits = bits;
    mWords = words;
    mWidth = width;
    mHeight = height;
    mStride = stride;
    memset(bits, 0, static_cast<size_t>(words) * 4);
}

void BitArray2D::FillRect(int x, int y, int w, int h, bool value) {
    int x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 >= mWidth) x1 = mWidth;
    if (y1 >= mHeight) y1 = mHeight;
    if (x1 <= x || y >= y1) return;
    uint32_t first = 1u << (x & 31);
    for (int row = y; row < y1; row++) {
        uint32_t mask = first;
        for (int col = x; col < x1; col++) {
            uint32_t* word = &mBits[mStride * static_cast<unsigned>(row) + (static_cast<unsigned>(col) >> 5)];
            if (value) *word |= mask;
            else *word &= ~mask;
            mask = (mask << 1) | (mask >> 31);
        }
    }
}

bool BitArray2D::AnyInRect(int x, int y, int w, int h) const {
    int x1 = x + w, y1 = y + h;
    if (x < 0 || y < 0 || x1 >= mWidth || y1 >= mHeight) {
        if (x < x1 && y < y1) return true;
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x1 >= mWidth) x1 = mWidth;
        if (y1 >= mHeight) y1 = mHeight;
    }
    if (x1 <= x || y >= y1) return false;
    for (int row = y; row < y1; row++)
        for (int col = x; col < x1; col++)
            if (mBits[(static_cast<unsigned>(col) >> 5) + mStride * static_cast<unsigned>(row)] & (1u << (col & 31))) return true;
    return false;
}

bool BitArray2D::FindSetBit(int* x, int* y, unsigned* cursor) const {
    unsigned i = (cursor && *cursor < mWords) ? *cursor : 0;
    unsigned count = mWords;
    if (count == 0) return false;
    unsigned tried = 0;
    while (mBits[i] == 0) {
        if (++i == count) i = 0;
        if (++tried == count) return false;
    }
    *y = static_cast<int>(i / mStride);
    uint32_t word = mBits[i];
    int bit = 0;
    while (!(word & 1)) { word >>= 1; bit++; }
    *x = static_cast<int>((i % mStride) << 5) + bit;
    if (cursor) *cursor = i;
    return true;
}

} // namespace gpg
