#pragma once
#include "gpg/MemBuffer.h"
#include "gpg/Stream.h"
#include "gpg/TimedMutex.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Moho {

struct SZipLocalFileHeader {
    uint16_t flags, method, time, date;
    uint32_t compressedSize, size;
    std::string name;
    uint32_t localOffset, dataOffset;
};

// A seekable ZIP stream. A successful Read shares the decoded bytes with
// other readers while they still hold them. Copy always owns a new block.
class ZipArchive {
public:
    using StreamPtr = std::shared_ptr<gpg::Stream>;
    using Reopen = StreamPtr (*)(const char*);
    explicit ZipArchive(StreamPtr stream);
    ZipArchive(std::string path, Reopen open);                                   // 0x489550
    ZipArchive(const ZipArchive&) = delete;
    ZipArchive& operator=(const ZipArchive&) = delete;

    unsigned Count() const { return unsigned(mEntries.size()); }
    const SZipLocalFileHeader& Header(unsigned index) const { return mEntries.at(index).header; }
    const std::string& Name(unsigned index) const { return Header(index).name; } // 0x48a070
    uint32_t Size(unsigned index) const { return Header(index).size; }           // 0x48a080
    uint64_t FileTime(unsigned index) const;                                    // 0x48a090
    int Find(const std::string& name) const;                                     // 0x48ab90
    std::unique_ptr<gpg::Stream> Open(unsigned index);
    std::unique_ptr<gpg::Stream> Open(const std::string& name);
    gpg::MemBuffer<const char> Read(unsigned index);
    gpg::MemBuffer<char> Copy(unsigned index);
    gpg::MemBuffer<const char> Read(const std::string& name) { return Read(unsigned(Find(name))); } // 0x48acc0
    gpg::MemBuffer<char> Copy(const std::string& name) { return Copy(unsigned(Find(name))); }       // 0x48ad00

    // The optional stream pool is separate from the weak cache used by Read.
    // The holder of an index has exclusive use until ReleaseStream. Finish
    // using the stream and drop any local handles before returning that index.
    // The path matters only when growing the pool. An idle slot keeps its
    // original open stream and cursor, regardless of the requested path.
    unsigned AcquireStream(const std::string& path);                            // 0x48a290
    unsigned AcquireStream() { return AcquireStream(mPath); }
    StreamPtr GetStream(unsigned index);
    void ReleaseStream(unsigned index);
private:
    struct Source {
        StreamPtr stream;
        bool inUse;
    };
    struct Entry {
        SZipLocalFileHeader header;
        std::weak_ptr<char> bytes;
    };
    struct Less {
        bool operator()(const std::string&, const std::string&) const;
    };
    StreamPtr OpenSource() const;
    void Scan();
    bool SeekData(gpg::Stream&, SZipLocalFileHeader&);

    std::string mPath;
    StreamPtr mStream;
    Reopen mReopen = nullptr;
    uint64_t mLength = 0;
    std::vector<Entry> mEntries;
    std::map<std::string,unsigned,Less> mByName;
    std::vector<Source> mSources;                                              // x86 +0x24
    gpg::TimedMutex mSourceLock;                                               // x86 +0x34
};

} // namespace Moho
