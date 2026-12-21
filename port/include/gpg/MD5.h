// gpg MD5: literal 64-bit port of exe 0xb7f3f0 .. 0xb7fda0 (RFC 1321). The class has no RTTI name.
#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace gpg {

using MD5Digest=std::array<uint32_t,4>; // 0x46fbd0 compares all four words

struct MD5Context {              // 0x60 bytes in the original
    uint32_t mState[4];          // +0
    unsigned char mBuffer[64];   // +0x10
    uint32_t mCount;             // +0x50: bytes waiting in mBuffer
    uint32_t mPad54;             // +0x54: never written
    uint64_t mTotal;             // +0x58: bytes fed so far

    MD5Context()=default;
    MD5Context(const void* data,unsigned size) { Init(); Update(data,size); } // 0x46fc40

    // 0xb7f3f0 (eax = this)
    void Init();
    // 0xb7f420 (esi = this, eax = size, stack = data)
    void Update(const void* data, unsigned size);
    // 0xb7fcd0 (esi = this, edi = digest): the digest of everything fed so far. The padding is written into
    // mBuffer, but mState, mCount and mTotal stay as they are, so the context is not reset by this.
    void Final(uint32_t digest[4]);
    // 0xb7f320: lowercase hex in memory byte order.
    static std::string Hex(const uint32_t digest[4]);
    // 0xb7f590 (eax = block, stack = state): one 64-byte block.
    static void Transform(const unsigned char* block, uint32_t state[4]);
};

} // namespace gpg
