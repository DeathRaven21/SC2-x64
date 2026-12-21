// gpg::Stream: literal 64-bit port of the base class at exe 0xb831d0 .. 0xb83280 (vtable 0x13a6bc8).
// The exe keeps the class name (RTTI) but no member names; the virtual names follow what each slot does.
// 32-bit layout: vtable, read start / position / end, write start / position / end = 0x1c bytes.
// In this game's build the base implementations return zero instead of throwing (the UnsupportedOperation
// exception class still exists at 0xb830b0 but nothing constructs it).
#pragma once
#include <cstdint>
#include <string>

namespace gpg {

class Stream {
public:
    enum Mode { ModeNone = 0, ModeReceive = 1, ModeSend = 2, ModeBoth = 3 };
    enum SeekOrigin { OriginBegin = 0, OriginCurrent = 1, OriginEnd = 2 };

    Stream() = default;                                                   // 0xb831f0 sets the vtable
    virtual ~Stream();                                                    // slot 0: 0xb831d0
    virtual int64_t VirtTell(Mode mode);                                  // slot 1: 0xb83200
    virtual int64_t VirtSeek(Mode mode, SeekOrigin origin, int64_t pos);  // slot 2: 0xb83210
    virtual unsigned VirtRead(char* buffer, unsigned length);             // slot 3: 0xb83220
    virtual unsigned VirtReadNonBlocking(char* buffer, unsigned length);  // slot 4: 0xb83230 (calls slot 3)
    virtual void VirtUnGetByte(int byte);                                 // slot 5: 0xb83240
    virtual bool VirtAtEnd();                                             // slot 6: 0xb83250
    virtual bool VirtWrite(const char* data, unsigned length);            // slot 7: 0xb83260
    virtual bool VirtFlush();                                             // slot 8: 0xb83270
    virtual bool VirtClose(Mode mode);                                    // slot 9: 0xb83280

    char* mReadStart = nullptr;
    char* mReadPos = nullptr;
    char* mReadEnd = nullptr;
    char* mWriteStart = nullptr;
    char* mWritePos = nullptr;
    char* mWriteEnd = nullptr;

    // Fast paths used by the stream adapters at 0x441d20 and 0x441d60.
    // If the entire range does not fit, the virtual call gets the whole request.
    unsigned ReadBlock(char* data, unsigned length);
    bool WriteBlock(const char* data, unsigned length);

    // The original byte adapter reads the buffered byte or asks VirtRead
    // for one byte. Expose the short-read status to binary format readers.
    bool ReadUInt8(uint8_t& value) {                                      // 0x46d500
        value = 0;
        return ReadBlock(reinterpret_cast<char*>(&value),1) == 1;
    }

    // The file formats store little-endian four-byte values. Preserve the
    // whole-request fallback and let callers detect short input or output.
    bool ReadUInt32(uint32_t& value) {                                    // 0x44b280
        value = 0;
        return ReadBlock(reinterpret_cast<char*>(&value),sizeof value) == sizeof value;
    }
    bool WriteUInt32(uint32_t value) {                                    // 0x44b2c0
        return WriteBlock(reinterpret_cast<const char*>(&value),sizeof value);
    }

    bool AtEnd() { return mReadPos==mReadEnd && VirtAtEnd(); }                 // 0x4b06e0

    // 0x46fcb0 (ecx = this): the next byte, or -1 at the end. From the read buffer when it has one, else VirtRead.
    int GetByte() {
        if (mReadPos != mReadEnd) return static_cast<unsigned char>(*mReadPos++);
        char c;
        return VirtRead(&c, 1) >= 1 ? static_cast<unsigned char>(c) : -1;
    }
    std::string ReadCString() {                                         // 0x45df50
        std::string result;
        for (int byte; (byte=GetByte())>0; ) result.push_back(static_cast<char>(byte));
        return result;
    }
    // 0xb83460 (ecx = this, stack = byte): one byte into the write buffer when it has room, else VirtWrite.
    void PutByte(char c) {
        if (mWritePos != mWriteEnd) *mWritePos++ = c;
        else VirtWrite(&c, 1);
    }
};

} // namespace gpg
