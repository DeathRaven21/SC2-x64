#include "gpg/ZLibOutputFilterStream.h"
#include "RawDeflate.h"
#include <cstring>

namespace gpg {

ZLibOutputFilterStream::ZLibOutputFilterStream(Stream& sink, int filter)
    : mSink(sink), mFilter(filter) {
    mWriteStart = mWritePos = mBuffer;
    mWriteEnd = mBuffer + sizeof mBuffer;
    if (filter == Inflate)
        zlib::inflateInit2_(&mZ, -14, zlib::zlibVersion(), sizeof mZ);
    if (filter == Deflate)
        mEncoder = std::make_unique<RawDeflate>(*this);
}

ZLibOutputFilterStream::~ZLibOutputFilterStream() { // 0xb837e0
    VirtClose(ModeBoth);
    if (mFilter == Inflate) zlib::inflateEnd(&mZ);
}

bool ZLibOutputFilterStream::VirtWrite(const char* data, unsigned n) { // 0xb83850
    if (mClosed) return false;
    if (mWritePos != mWriteStart) {
        if (!Pump(mWriteStart, unsigned(mWritePos - mWriteStart), 0)) return false;
        mWritePos = mWriteStart;
    }
    return Pump(data, n, 0);
}
bool ZLibOutputFilterStream::VirtFlush() { // 0xb838a0
    if (mClosed || !Pump(mWriteStart, unsigned(mWritePos - mWriteStart), 2)) return false;
    mWritePos = mWriteStart;
    return true;
}
bool ZLibOutputFilterStream::VirtClose(Mode mode) { // 0xb838d0
    if ((mode & ModeSend) && !mClosed) {
        if (!Pump(mWriteStart, unsigned(mWritePos - mWriteStart), 4)) return false;
        mClosed = true; // the original leaves mWritePos unchanged here
    }
    return true;
}

bool ZLibOutputFilterStream::Pump(const char* data, unsigned n, int flush) { // 0xb83910
    if (mEnded) return n == 0;
    if (mEncoder) {
        mEncoder->Encode(reinterpret_cast<const uint8_t*>(data),n,flush);
        return true;
    }
    if (mFilter != Inflate) return false;
    uint8_t output[1024];
    mZ.in = reinterpret_cast<const uint8_t*>(data);
    mZ.availableIn = n;
    for (;;) {
        mZ.out = output;
        mZ.availableOut = sizeof output;
        int rc = zlib::inflate(&mZ,flush);
        unsigned count = unsigned(mZ.out - output);
        if (rc == -5 && !count) return true; // no more progress
        if (rc == 1) mEnded = true;
        else if (rc != 0 && rc != -5) return false;

        if (count) Forward(output,count);
        if (mEnded) return !mZ.availableIn;
    }
}

void ZLibOutputFilterStream::Forward(const uint8_t* output, unsigned count) {
    if (mSink.mWritePos && count <= unsigned(mSink.mWriteEnd - mSink.mWritePos)) {
        std::memcpy(mSink.mWritePos, output, count);
        mSink.mWritePos += count;
    } else {
        // The sink's failure status is ignored by this build.
        mSink.VirtWrite(reinterpret_cast<const char*>(output), count);
    }
}

} // namespace gpg
