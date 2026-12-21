// See include/gpg/Stream.h.
#include "gpg/Stream.h"

#include <cstring>

namespace gpg {

unsigned Stream::ReadBlock(char* data, unsigned length) {
    if (!length) return 0;
    if (!mReadPos || length > size_t(mReadEnd - mReadPos)) return VirtRead(data,length);
    std::memcpy(data,mReadPos,length);
    mReadPos += length;
    return length;
}

bool Stream::WriteBlock(const char* data, unsigned length) {
    if (!length) return true;
    if (!mWritePos || length > size_t(mWriteEnd - mWritePos)) return VirtWrite(data,length);
    std::memcpy(mWritePos,data,length);
    mWritePos += length;
    return true;
}

Stream::~Stream() {}
int64_t Stream::VirtTell(Mode) { return 0; }
int64_t Stream::VirtSeek(Mode, SeekOrigin, int64_t) { return 0; }
unsigned Stream::VirtRead(char*, unsigned) { return 0; }
unsigned Stream::VirtReadNonBlocking(char* buffer, unsigned length) { return VirtRead(buffer, length); }
void Stream::VirtUnGetByte(int) {}
bool Stream::VirtAtEnd() { return false; }
bool Stream::VirtWrite(const char*, unsigned) { return false; }
bool Stream::VirtFlush() { return false; }
bool Stream::VirtClose(Mode) { return false; }

} // namespace gpg
