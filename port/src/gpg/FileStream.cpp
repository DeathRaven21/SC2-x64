// See include/gpg/FileStream.h.
#include "gpg/FileStream.h"
#include "gpg/Platform.h"
#include "gpg/Str.h"
#include <cstring>

namespace gpg {

static const uint32_t kSeekMethod[3] = {0, 1, 2};                         // 0x13a6ae8: begin, current, end
static const uint32_t kCreation[8] = {2, 1, 4, 3, 5, 0, 0, 0};            // 0x13a6af4
static void* const kInvalidHandle = reinterpret_cast<void*>(static_cast<intptr_t>(-1));

// 0xb81790
FileStream::FileStream(const char* name, Mode mode, unsigned options) : mHandle(nullptr), mModes(0), mBuffer(AllocMemBuffer(0x1000)) {
    Open(name, mode, options);
}

// 0xb818c0
FileStream::~FileStream() { FileStream::VirtClose(static_cast<Mode>(mModes)); }

// 0xb81d90
bool FileStream::Open(const char* name, Mode mode, unsigned options) {
    std::wstring wide = STR_Utf8ToWide(name);
    uint32_t access = static_cast<uint32_t>((mode & 2) | (static_cast<uint32_t>(mode) * 4)) << 29;   // 1 -> GENERIC_READ, 2 -> GENERIC_WRITE
    mHandle = PLAT_CreateFileW(wide.c_str(), access, (options >> 3) & 3, kCreation[options & 7], ((options & 0x20) << 21) | 0x80);
    if (mHandle == kInvalidHandle) return false;
    mModes = static_cast<unsigned>(mode);
    return true;
}

// 0xb81e30: puts the file position back where the reader logically is, then writes.
bool FileStream::FlushWrite(const char* data, unsigned length) {
    if (mReadPos != mReadEnd) {
        if (!PLAT_SetFilePointerEx(mHandle, static_cast<int32_t>(mReadPos - mReadEnd), nullptr, 1)) return false;
    }
    mReadStart = mReadPos = mReadEnd = nullptr;
    if (length != 0) {
        uint32_t written;
        if (!PLAT_WriteFile(mHandle, data, length, &written)) return false;
    }
    mWriteStart = mWritePos = mBuffer.mBegin;
    mWriteEnd = mBuffer.mBegin + (mBuffer.mEnd - mBuffer.mBegin);
    return true;
}

// 0xb81ec0
unsigned FileStream::ReadRaw(char* buffer, unsigned length) {
    if (mWritePos != mWriteStart) {
        if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return 0;
    }
    mWriteStart = mWritePos = mWriteEnd = nullptr;
    uint32_t got = 0;
    bool ok = PLAT_ReadFile(mHandle, buffer, length, &got);
    return ok ? got : 0;
}

// 0xb81960
int64_t FileStream::VirtTell(Mode mode) {
    if ((mModes & mode) == 0) return 0;
    int64_t pos = 0;
    if (!PLAT_SetFilePointerEx(mHandle, 0, &pos, 1)) return 0;
    if (mReadEnd != mReadPos) pos -= static_cast<int32_t>(mReadEnd - mReadPos);
    if (mWritePos != mWriteStart) pos += static_cast<int32_t>(mWritePos - mWriteStart);
    return pos;
}

// 0xb819e0
int64_t FileStream::VirtSeek(Mode mode, SeekOrigin origin, int64_t offset) {
    if ((mModes & mode) == 0) return 0;
    if (static_cast<unsigned>(origin) > 2) return 0;
    if (mWritePos != mWriteStart) {
        if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return 0;
    }
    if (mReadPos != mReadEnd && origin == OriginCurrent) offset -= static_cast<int32_t>(mReadEnd - mReadPos);
    int64_t pos = 0;
    if (!PLAT_SetFilePointerEx(mHandle, offset, &pos, kSeekMethod[origin])) return 0;
    mReadStart = mReadPos = mReadEnd = nullptr;
    mWriteStart = mWritePos = mWriteEnd = nullptr;
    return pos;
}

// 0xb81a80
unsigned FileStream::VirtRead(char* buffer, unsigned length) {
    if ((mModes & 1) == 0) return 0;
    unsigned available = static_cast<unsigned>(mReadEnd - mReadPos);
    unsigned total = 0;
    unsigned remaining = length;
    while (available < remaining) {
        if (available != 0) {
            // [original behaviour, kept: the destination is buffer + total although buffer itself is advanced as
            // well. The first time total is 0; a second time (a short read at the end of the file after a partly
            // used buffer) the bytes land `total` too far.]
            memcpy(buffer + total, mReadPos, available);
            mReadPos += available;
            buffer += available;
            total += available;
            remaining -= available;
        }
        unsigned bufferSize = static_cast<unsigned>(mBuffer.mEnd - mBuffer.mBegin);
        if (remaining < bufferSize) {
            char* into = mBuffer.mBegin;
            if (mWritePos != mWriteStart) {
                if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return total;
            }
            mWriteStart = mWritePos = mWriteEnd = nullptr;
            uint32_t got = 0;
            if (!PLAT_ReadFile(mHandle, into, bufferSize, &got) || got == 0) return total;
            mReadStart = mReadPos = mBuffer.mBegin;
            mReadEnd = mBuffer.mBegin + got;
        } else {
            if (mWritePos != mWriteStart) {
                if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return total;
            }
            mWriteStart = mWritePos = mWriteEnd = nullptr;
            uint32_t got = 0;
            if (!PLAT_ReadFile(mHandle, buffer, remaining, &got) || got == 0) return total;
            buffer += got;
            total += got;
            remaining -= got;
        }
        available = static_cast<unsigned>(mReadEnd - mReadPos);
    }
    memcpy(buffer, mReadPos, remaining);
    mReadPos += remaining;
    return remaining + total;
}

// 0xb81be0
bool FileStream::VirtAtEnd() {
    if ((mModes & 1) == 0) return false;
    if (mReadPos != mReadEnd) return false;
    unsigned got = ReadRaw(mBuffer.mBegin, static_cast<unsigned>(mBuffer.mEnd - mBuffer.mBegin));
    mReadStart = mReadPos = mBuffer.mBegin;
    mReadEnd = mBuffer.mBegin + got;
    return got == 0;
}

// 0xb81c20
bool FileStream::VirtWrite(const char* data, unsigned length) {
    if ((mModes & 2) == 0) return false;
    unsigned room = static_cast<unsigned>(mWriteEnd - mWritePos);
    if (length <= room) {
        memcpy(mWritePos, data, length);
        mWritePos += length;
        return true;
    }
    if (room != 0) {
        unsigned rest = length - room;
        if (rest < static_cast<unsigned>(mBuffer.mEnd - mBuffer.mBegin)) {      // fill the buffer first, the rest fits the next one
            memcpy(mWritePos, data, room);
            mWritePos += room;
            data += room;
            length = rest;
        }
    }
    if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return false;
    if (length < static_cast<unsigned>(mBuffer.mEnd - mBuffer.mBegin)) {
        memcpy(mWritePos, data, length);
        mWritePos += length;
        return true;
    }
    return FlushWrite(data, length);
}

// 0xb81cd0
bool FileStream::VirtFlush() {
    if ((mModes & 2) == 0) return false;
    if (mWritePos != mWriteStart) {
        if (!FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart))) return false;
    }
    return true;
}

// 0xb81d00
bool FileStream::VirtClose(Mode mode) {
    if (mode & mModes & 2) {
        if (mWritePos != mWriteStart) FlushWrite(mWriteStart, static_cast<unsigned>(mWritePos - mWriteStart));
        mModes &= ~2u;
        mWriteStart = mWritePos = mWriteEnd = nullptr;
    }
    if (mModes & mode & 1) {
        mReadStart = mReadPos = mReadEnd = nullptr;
        mModes &= ~1u;
    }
    if (mModes == 0 && mHandle != kInvalidHandle) {
        PLAT_CloseHandle(mHandle);
        mHandle = kInvalidHandle;
        mBuffer.mData.reset();
        mBuffer.mBegin = mBuffer.mEnd = nullptr;
    }
    return true;
}

} // namespace gpg
