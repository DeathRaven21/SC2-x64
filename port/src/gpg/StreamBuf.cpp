#include "gpg/StreamBuf.h"
#include "gpg/Platform.h"
#include <algorithm>
#include <cstring>

namespace gpg {

DebugOutputStreambuf::DebugOutputStreambuf() { setp(mBuffer, mBuffer + 256); }
DebugOutputStreambuf::~DebugOutputStreambuf() { sync(); } // 0xb7b280

int DebugOutputStreambuf::overflow(int c) { // 0xb7b2e0
    sync();
    if (c != traits_type::eof()) sputc(traits_type::to_char_type(c));
    return c;
}
int DebugOutputStreambuf::sync() { // 0xb7b330
    if (pptr() != mBuffer) {
        *pptr() = 0;
        PLAT_OutputDebugStringA(mBuffer);
    }
    setp(mBuffer, mBuffer + 256);
    return 0;
}

PipeBuf::PipeBuf() : mBlocks(1) {
    char* data = mBlocks.front().data();
    setg(data, data, data);
    setp(data, data + BlockSize);
    mReadable = mCommitted = data;
}

char* PipeBuf::Append() {
    std::lock_guard<std::mutex> lock(mMutex);
    char* data = mBlocks.emplace_back().data();
    if (mBlocks.size() == 2) mReadable = epptr();
    mCommitted = data;
    return data;
}

int PipeBuf::overflow(int c) { // 0xb7b5a0
    if (c == traits_type::eof()) return c;
    if (pptr() != epptr()) {
        *pptr() = traits_type::to_char_type(c);
        pbump(1);
    } else {
        char* data = Append();
        *data = traits_type::to_char_type(c);
        setp(data + 1, data + BlockSize);
    }
    return c;
}
std::streamsize PipeBuf::xsputn(const char* data, std::streamsize n) { // 0xb7b680
    std::streamsize left = n;
    while (left > 0) {
        if (pptr() == epptr()) {
            char* block = Append();
            setp(block, block + BlockSize);
        }
        const auto take = std::min<std::streamsize>(epptr() - pptr(), left);
        std::memcpy(pptr(), data, take);
        pbump(static_cast<int>(take));
        data += take;
        left -= take;
    }
    return n;
}
std::streamsize PipeBuf::showmanyc() { // 0xb7b7a0
    std::lock_guard<std::mutex> lock(mMutex);
    std::streamsize n = mReadable - gptr();
    if (mBlocks.size() > 1) {
        n += (mBlocks.size() - 2) * BlockSize;
        n += mCommitted - mBlocks.back().data();
    }
    return n;
}

bool PipeBuf::Extend() {
    std::lock_guard<std::mutex> lock(mMutex);
    if (egptr() < mReadable) {
        setg(mBlocks.front().data(), gptr(), mReadable);
    } else {
        if (mBlocks.size() == 1) return false;
        mBlocks.pop_front();
        char* p = mBlocks.front().data();
        mReadable = mBlocks.size() == 1 ? mCommitted : p + BlockSize;
        setg(p, p, mReadable);
    }
    return true;
}
int PipeBuf::underflow() { // 0xb7b840
    while (gptr() == egptr())
        if (!Extend()) return traits_type::eof();
    return traits_type::to_int_type(*gptr());
}
std::streamsize PipeBuf::xsgetn(char* dest, std::streamsize n) { // 0xb7b9a0
    std::streamsize count = 0;
    while (count < n) {
        const auto take = std::min<std::streamsize>(egptr() - gptr(), n - count);
        std::memcpy(dest + count, gptr(), take);
        count += take;
        // 0xb7ba32 reloads the OLD read pointer when more data has been
        // published in the same block. Preserve the resulting repeated bytes.
        if (count == n || !Extend()) {
            gbump(static_cast<int>(take));
            break;
        }
    }
    return count;
}
int PipeBuf::sync() { // 0xb7bb30
    std::lock_guard<std::mutex> lock(mMutex);
    mCommitted = pptr();
    if (mBlocks.size() == 1) mReadable = mCommitted;
    return 0;
}

} // namespace gpg
