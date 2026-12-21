#pragma once
#include "gpg/Stream.h"
#include "gpg/Zlib.h"
#include <memory>

namespace gpg {
class RawDeflate;

// 0xb83730, vtable 0x13a6c00. Both modes consume writes, with an unowned sink.
class ZLibOutputFilterStream : public Stream {
public:
    enum Filter { Inflate = 0, Deflate = 1 };
    ZLibOutputFilterStream(Stream& sink, int filter);
    ~ZLibOutputFilterStream() override;
    ZLibOutputFilterStream(const ZLibOutputFilterStream&) = delete;
    ZLibOutputFilterStream& operator=(const ZLibOutputFilterStream&) = delete;
    bool VirtWrite(const char* data, unsigned n) override;
    bool VirtFlush() override;
    bool VirtClose(Mode mode) override;
    bool Ended() const { return mEnded; }
    bool Closed() const { return mClosed; }
private:
    friend class RawDeflate;
    void Forward(const uint8_t* output, unsigned count);
    std::unique_ptr<RawDeflate> mEncoder;
    Stream& mSink;
    int mFilter;
    zlib::State mZ{};
    char mBuffer[1024];
    bool mEnded = false;
    bool mClosed = false;
    bool Pump(const char* data, unsigned n, int flush);
};

} // namespace gpg
