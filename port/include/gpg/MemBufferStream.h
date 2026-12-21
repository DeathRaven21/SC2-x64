// gpg::MemBufferStream: literal 64-bit port of exe 0xb81f30 .. 0xb823e0 (vtable 0x13a6b50).
// 32-bit layout: Stream (0x1c), MemBuffer<char> mOutput (+0x1c), MemBuffer<const char> mInput (+0x2c) = 0x3c bytes.
#pragma once
#include "gpg/MemBuffer.h"
#include "gpg/Stream.h"

namespace gpg {

class MemBufferStream : public Stream {
public:
    explicit MemBufferStream(unsigned size);                              // 0xb81f30: new empty buffer of this capacity
    MemBufferStream(const MemBuffer<char>& buffer, unsigned length);      // 0xb82000: read and write over a buffer
    explicit MemBufferStream(const MemBuffer<const char>& buffer);        // 0xb82090: read only
    ~MemBufferStream() override;                                          // 0x509fb0 / 0xb81fe0

    int64_t VirtTell(Mode mode) override;                                 // 0xb82120
    int64_t VirtSeek(Mode mode, SeekOrigin origin, int64_t pos) override; // 0xb82150
    unsigned VirtRead(char* buffer, unsigned length) override;            // 0xb822b0
    void VirtUnGetByte(int byte) override;                                // 0xb82310 (does nothing)
    bool VirtAtEnd() override;                                            // 0xb82320
    bool VirtWrite(const char* data, unsigned length) override;           // 0xb82340
    bool VirtFlush() override;                                            // 0xb823a0

    // 0xb823e0 (edi = this, stack = 64-bit size): a bigger buffer, at least `size` bytes; nothing happens when that
    // would be 2 GB or more. [Never returns when the current capacity is 0: the doubling loop of the original.]
    void Grow(int64_t size);

    MemBuffer<char> mOutput;
    MemBuffer<const char> mInput;
};

} // namespace gpg
