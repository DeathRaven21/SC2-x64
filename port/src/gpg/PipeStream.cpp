#include "gpg/PipeStream.h"
#include <algorithm>
#include <cstring>

namespace gpg {

PipeStream::PipeStream() : mBlocks(1) {
    mWriteStart = mWritePos = mReadStart = mReadPos = mReadEnd = mBlocks.front().data();
    mWriteEnd = mWriteStart + BlockSize;
}

unsigned PipeStream::Buffered() { // 0xb827a0
    std::lock_guard<std::mutex> lock(mMutex);
    if (mBlocks.size() == 1) return unsigned(mWriteStart - mReadPos);
    // Reorder the original arithmetic to subtract pointers within each
    // allocation. It uses readEnd, even if a read has yet to extend it.
    return unsigned(mReadEnd - mReadPos) + unsigned(mWriteStart - mBlocks.back().data())
           + unsigned(mBlocks.size() - 2) * BlockSize;
}

unsigned PipeStream::VirtRead(char* p, unsigned n) { return Read(p,n,true); } // 0xb82860
unsigned PipeStream::VirtReadNonBlocking(char* p, unsigned n) { return Read(p,n,false); } // 0xb82880

unsigned PipeStream::Read(char* dest, unsigned n, bool wait) { // 0xb828a0
    std::unique_lock<std::mutex> lock(mMutex);
    unsigned copied = 0;
    while (copied < n) {
        unsigned take = std::min(n - copied, unsigned(mReadEnd - mReadPos));
        if (take) {
            std::memcpy(dest + copied, mReadPos, take);
            mReadPos += take;
            copied += take;
            if (copied == n) break;
        }
        if (mBlocks.size() == 1) {
            if (mReadEnd != mWriteStart) mReadEnd = mWriteStart;
            else if (mClosed || !wait) break;
            else mChanged.wait(lock);
        } else if (mReadEnd != mReadStart + BlockSize) {
            mReadEnd = mReadStart + BlockSize;
        } else {
            mBlocks.pop_front();
            mReadPos = mReadStart = mBlocks.front().data();
            mReadEnd = mBlocks.size() == 1 ? mWriteStart : mReadStart + BlockSize;
        }
    }
    return copied;
}

bool PipeStream::VirtAtEnd() { // 0xb82ab0
    std::lock_guard<std::mutex> lock(mMutex);
    return mClosed && mReadPos == mWriteStart;
}

void PipeStream::Publish() {
    mWriteStart = mWritePos;
    mChanged.notify_all(); // 0x417090
}
bool PipeStream::VirtWrite(const char* src, unsigned n) { // 0xb82b30
    std::lock_guard<std::mutex> lock(mMutex);
    if (mClosed) return false;
    const unsigned room = unsigned(mWriteEnd - mWritePos);
    if (n > room) {
        if (room) std::memcpy(mWritePos, src, room);
        src += room;
        n -= room;
        while (n >= BlockSize) {
            std::memcpy(mBlocks.emplace_back().data(), src, BlockSize);
            src += BlockSize;
            n -= BlockSize;
        }
        // Overflow ends with a fresh block even when the remainder is zero.
        mWritePos = mBlocks.emplace_back().data();
        mWriteEnd = mWritePos + BlockSize;
    }
    if (n) std::memcpy(mWritePos, src, n);
    mWritePos += n;
    Publish();
    return true;
}
bool PipeStream::VirtFlush() { // 0xb82d50
    std::lock_guard<std::mutex> lock(mMutex);
    if (mClosed) return false;
    if (mWritePos != mWriteStart) Publish();
    return true;
}
bool PipeStream::VirtClose(Mode mode) { // 0xb82e50
    if (mode & ModeSend) {
        std::lock_guard<std::mutex> lock(mMutex);
        if (!mClosed) {
            mClosed = true;
            Publish();
        }
    }
    return true;
}

} // namespace gpg
