#pragma once
#include <array>
#include <list>
#include <mutex>
#include <streambuf>

namespace gpg {

// 0xb7b230, vtable 0x13a68c0. One extra byte for the terminator.
class DebugOutputStreambuf : public std::streambuf {
public:
    DebugOutputStreambuf();
    ~DebugOutputStreambuf() override;
protected:
    int_type overflow(int_type c) override;
    int sync() override;
private:
    char mBuffer[257];
};

// 0xb7b3b0, vtable 0x13a68fc. One producer and one consumer. Only the
// published extents and block transitions need to cross the lock.
class PipeBuf : public std::streambuf {
public:
    PipeBuf();
    ~PipeBuf() override = default;
protected:
    int_type overflow(int_type c) override;
    std::streamsize xsputn(const char* data, std::streamsize n) override;
    std::streamsize showmanyc() override;
    int_type underflow() override;
    std::streamsize xsgetn(char* dest, std::streamsize n) override;
    int sync() override;
private:
    static constexpr int BlockSize = 4096;
    using Block = std::array<char, BlockSize>;
    std::mutex mMutex;
    std::list<Block> mBlocks;
    char* mReadable;
    char* mCommitted;
    char* Append();
    bool Extend();
};

} // namespace gpg
