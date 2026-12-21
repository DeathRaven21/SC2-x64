// gpg::FileStream: literal 64-bit port of exe 0xb81790 .. 0xb81f20 (vtable 0x13a6b18).
// 32-bit layout: Stream (0x1c), file handle (+0x1c), open modes (+0x20: 1 reading, 2 writing),
// MemBuffer<char> 4096-byte buffer (+0x24) = 0x34 bytes. One buffer serves reading or writing, whichever came last.
// In this game's build a file that cannot be opened is not an error: the stream just has no modes and every
// operation returns zero (the IOError exception class still exists at 0xb816a0 but nothing constructs it).
#pragma once
#include "gpg/MemBuffer.h"
#include "gpg/Stream.h"

namespace gpg {

class FileStream : public Stream {
public:
    // Open options: bits 0-2 pick the creation mode (0 create always, 1 create new, 2 open always, 3 open existing,
    // 4 truncate existing), bits 3-4 are the Win32 share mode, bit 5 deletes the file on close.
    FileStream(const char* name, Mode mode, unsigned options);            // 0xb81790 (stack = this, name, options; edi = mode)
    ~FileStream() override;                                               // 0xb818c0 / 0xb81810

    int64_t VirtTell(Mode mode) override;                                 // 0xb81960
    int64_t VirtSeek(Mode mode, SeekOrigin origin, int64_t pos) override; // 0xb819e0
    unsigned VirtRead(char* buffer, unsigned length) override;            // 0xb81a80
    bool VirtAtEnd() override;                                            // 0xb81be0
    bool VirtWrite(const char* data, unsigned length) override;           // 0xb81c20
    bool VirtFlush() override;                                            // 0xb81cd0
    bool VirtClose(Mode mode) override;                                   // 0xb81d00

    bool Open(const char* name, Mode mode, unsigned options);             // 0xb81d90 (stack = this, name; eax = options, edi = mode)
    bool FlushWrite(const char* data, unsigned length);                   // 0xb81e30 (esi = this)
    unsigned ReadRaw(char* buffer, unsigned length);                      // 0xb81ec0 (eax = this)

    void* mHandle;
    unsigned mModes;
    MemBuffer<char> mBuffer;
};

} // namespace gpg
