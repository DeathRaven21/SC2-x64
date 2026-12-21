// See include/gpg/MemBufferStream.h.
#include "gpg/MemBufferStream.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace gpg {

// 0xb5aa70
MemBuffer<char> AllocMemBuffer(unsigned size) {
    char* p = static_cast<char*>(malloc(size ? size : 1));
    if (!p) throw std::bad_alloc();
    memset(p, 0, size);
    return MemBuffer<char>(std::shared_ptr<char>(p, free), p, p + size);
}

// 0xb5abb0
MemBuffer<char> CopyMemBuffer(const void* source, unsigned size) {
    if (size == 0) return MemBuffer<char>();
    char* p = static_cast<char*>(malloc(size));
    if (!p) throw std::bad_alloc();
    memcpy(p, source, size);
    return MemBuffer<char>(std::shared_ptr<char>(p, free), p, p + size);
}

// 0xb81f30
MemBufferStream::MemBufferStream(unsigned size) : mOutput(AllocMemBuffer(size)), mInput(mOutput) {
    mReadStart = mReadPos = mReadEnd = const_cast<char*>(mInput.mBegin);
    mWriteStart = mWritePos = mOutput.mBegin;
    mWriteEnd = mOutput.mBegin + (mOutput.mEnd - mOutput.mBegin);
}

// 0xb82000
MemBufferStream::MemBufferStream(const MemBuffer<char>& buffer, unsigned length) : mOutput(buffer), mInput(buffer) {
    mReadStart = mReadPos = const_cast<char*>(mInput.mBegin);
    mReadEnd = mReadStart + length;
    mWriteStart = mWritePos = mOutput.mBegin;
    mWriteEnd = mOutput.mBegin + length;
}

// 0xb82090
MemBufferStream::MemBufferStream(const MemBuffer<const char>& buffer) : mInput(buffer) {
    mReadStart = mReadPos = const_cast<char*>(mInput.mBegin);
    mReadEnd = mReadStart + (buffer.mEnd - buffer.mBegin);
}

MemBufferStream::~MemBufferStream() {}

// 0xb82120
int64_t MemBufferStream::VirtTell(Mode mode) {
    if (mode == ModeReceive) return static_cast<int32_t>(mReadPos - mReadStart);
    if (mode == ModeSend) return static_cast<int32_t>(mWritePos - mWriteStart);
    return 0;
}

// 0xb82150
int64_t MemBufferStream::VirtSeek(Mode mode, SeekOrigin origin, int64_t offset) {
    if (mWritePos != nullptr && mReadEnd < mWritePos) mReadEnd = mWritePos;
    int64_t readPos = static_cast<int32_t>(mReadPos - mReadStart);
    uint32_t size = static_cast<uint32_t>(mReadEnd - mReadStart);
    int64_t size64 = static_cast<int32_t>(size);
    int64_t result = 0;
    if (mode & ModeReceive) {
        if (origin == OriginBegin) readPos = offset;
        else if (origin == OriginCurrent) readPos += offset;
        else if (origin == OriginEnd) readPos = size64 + offset;
        result = readPos;
    }
    int64_t writePos = static_cast<int32_t>(mWritePos - mWriteStart);
    if (mode & ModeSend) {
        if (origin == OriginBegin) writePos = offset;
        else if (origin == OriginCurrent) writePos += offset;
        else if (origin == OriginEnd) writePos = size64 + offset;
        result = writePos;
    }
    int64_t furthest = readPos < writePos ? writePos : readPos;
    if (size64 < furthest) {
        // past the end: make room, and the gap reads as zeros
        if (furthest >= 0 && ((furthest >> 32) > 0 || static_cast<uint32_t>(mOutput.mEnd - mOutput.mBegin) < static_cast<uint32_t>(furthest)))
            Grow(furthest);
        memset(mOutput.mBegin + size, 0, static_cast<uint32_t>(furthest) - size);
    }
    mWritePos = mWriteStart + static_cast<int32_t>(writePos);
    mReadPos = mReadStart + static_cast<int32_t>(readPos);
    return result;
}

// 0xb822b0
unsigned MemBufferStream::VirtRead(char* buffer, unsigned length) {
    if (mWritePos != nullptr && mReadEnd < mWritePos) mReadEnd = mWritePos;
    unsigned available = static_cast<unsigned>(mReadEnd - mReadPos);
    if (available < length) {
        memcpy(buffer, mReadPos, available);
        mReadPos = mReadEnd;
        return available;
    }
    memcpy(buffer, mReadPos, length);
    mReadPos += length;
    return length;
}

// 0xb82310
void MemBufferStream::VirtUnGetByte(int) {}

// 0xb82320
bool MemBufferStream::VirtAtEnd() {
    if (mWritePos != nullptr && mReadEnd < mWritePos) mReadEnd = mWritePos;
    return mReadPos == mReadEnd;
}

// 0xb82340
bool MemBufferStream::VirtWrite(const char* data, unsigned length) {
    if (mOutput.mBegin == nullptr) return false;
    if (mWriteEnd < mWritePos + length) {
        int32_t need = static_cast<int32_t>(static_cast<uint32_t>(mWritePos - mWriteStart) + length);
        Grow(need);
    }
    memcpy(mWritePos, data, length);
    mWritePos += length;
    if (mReadEnd < mWritePos) mReadEnd = mWritePos;
    return true;
}

// 0xb823a0
bool MemBufferStream::VirtFlush() {
    if (mWritePos != nullptr && mReadEnd < mWritePos) mReadEnd = mWritePos;
    return true;
}

// 0xb823e0
void MemBufferStream::Grow(int64_t size) {
    if ((size >> 32) != 0 || static_cast<uint32_t>(size) > 0x7fffffffu) return;
    uint64_t capacity = static_cast<uint32_t>(static_cast<uint32_t>(mOutput.mEnd - mOutput.mBegin) * 2u);
    while (capacity < static_cast<uint64_t>(size)) capacity *= 2;
    if (capacity > 0x7fffffffu) return;

    MemBuffer<char> bigger = AllocMemBuffer(static_cast<unsigned>(capacity));
    size_t used = (mWritePos == nullptr || mWritePos <= mReadEnd) ? static_cast<size_t>(mReadEnd - mReadStart)
                                                                  : static_cast<size_t>(mWritePos - mWriteStart);
    memcpy(bigger.mBegin, mOutput.mBegin, used);
    ptrdiff_t writeOffset = mWritePos - mWriteStart;
    mOutput = bigger;
    mWriteStart = mOutput.mBegin;
    mWritePos = mOutput.mBegin + writeOffset;
    mWriteEnd = mOutput.mBegin + (mOutput.mEnd - mOutput.mBegin);
    ptrdiff_t readOffset = mReadPos - mReadStart;
    mInput = MemBuffer<const char>(bigger);
    mReadStart = const_cast<char*>(mInput.mBegin);
    mReadPos = mReadStart + readOffset;
    mReadEnd = mReadStart + static_cast<uint32_t>(size);
}

} // namespace gpg
