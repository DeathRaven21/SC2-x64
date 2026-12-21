#pragma once
#include "gpg/Stream.h"
#include <array>
#include <condition_variable>
#include <list>
#include <mutex>

namespace gpg {

// 0xb825c0, vtable 0x13a6b7c. Inline writes remain private until publication.
// The inherited fast paths assume one reader and one writer.
class PipeStream : public Stream {
public:
    PipeStream();
    ~PipeStream() override = default;
    unsigned Buffered();
    unsigned VirtRead(char* dest, unsigned n) override;
    unsigned VirtReadNonBlocking(char* dest, unsigned n) override;
    bool VirtAtEnd() override;
    bool VirtWrite(const char* data, unsigned n) override;
    bool VirtFlush() override;
    bool VirtClose(Mode mode) override;
private:
    static constexpr unsigned BlockSize = 4096;
    std::mutex mMutex;
    bool mClosed = false;
    std::condition_variable mChanged;
    std::list<std::array<char, BlockSize>> mBlocks;

    unsigned Read(char* dest, unsigned n, bool wait);
    void Publish();
};

} // namespace gpg
