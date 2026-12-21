// gpg MD5: literal 64-bit port. See include/gpg/MD5.h.
#include "gpg/MD5.h"
#include <cstring>

namespace gpg {

std::string MD5Context::Hex(const uint32_t digest[4]) {
    static constexpr char digits[] = "0123456789abcdef";
    const auto* bytes = reinterpret_cast<const unsigned char*>(digest);
    std::string result(32, '\0');
    for (unsigned i = 0; i < 16; ++i) {
        result[i * 2] = digits[bytes[i] >> 4];
        result[i * 2 + 1] = digits[bytes[i] & 15];
    }
    return result;
}

void MD5Context::Init() {
    mCount = 0;
    mTotal = 0;
    mState[0] = 0x67452301;
    mState[1] = 0xefcdab89;
    mState[2] = 0x98badcfe;
    mState[3] = 0x10325476;
}

void MD5Context::Update(const void* data, unsigned size) {
    const unsigned char* p = static_cast<const unsigned char*>(data);
    mTotal += size;
    if (mCount != 0) {
        unsigned n = 64 - mCount;
        if (n >= size) n = size;
        memcpy(mBuffer + mCount, p, n);
        mCount += n;
        if (mCount < 64) return;
        Transform(mBuffer, mState);
        size -= n;
        mCount = 0;
        p += n;
    }
    for (unsigned blocks = size >> 6; blocks != 0; blocks--) {
        Transform(p, mState);
        p += 64;
        size -= 64;
    }
    if (size != 0) {
        memcpy(mBuffer, p, size);
        mCount = size;
    }
}

void MD5Context::Final(uint32_t digest[4]) {
    digest[0] = mState[0];
    digest[1] = mState[1];
    digest[2] = mState[2];
    digest[3] = mState[3];
    mBuffer[mCount] = 0x80;
    unsigned rest = 63 - mCount;
    unsigned char* after = mBuffer + mCount + 1;
    uint64_t bits = mTotal * 8;
    if (rest >= 8) {
        memset(after, 0, rest - 8);
        memcpy(mBuffer + 0x38, &bits, 8);
        Transform(mBuffer, digest);
        return;
    }
    memset(after, 0, rest);
    Transform(mBuffer, digest);
    unsigned char last[64];
    memset(last, 0, 0x38);
    memcpy(last + 0x38, &bits, 8);
    Transform(last, digest);
}

namespace {
inline uint32_t Rol(uint32_t v, int s) { return (v << s) | (v >> (32 - s)); }
} // namespace

void MD5Context::Transform(const unsigned char* block, uint32_t state[4]) {
    static const uint32_t kT[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static const int kS[4][4] = {{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};
    uint32_t x[16];
    memcpy(x, block, 64);
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int k;
        switch (i >> 4) {
        case 0: f = (b & c) | (~b & d); k = i; break;
        case 1: f = (b & d) | (c & ~d); k = (5 * i + 1) & 15; break;
        case 2: f = b ^ c ^ d; k = (3 * i + 5) & 15; break;
        default: f = c ^ (b | ~d); k = (7 * i) & 15; break;
        }
        uint32_t next = b + Rol(a + f + x[k] + kT[i], kS[i >> 4][i & 3]);
        a = d;
        d = c;
        c = b;
        b = next;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

} // namespace gpg
