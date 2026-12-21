#include "ZipArchive.h"
#include "Disk.h"
#include "gpg/CStringLess.h"
#include "gpg/Log.h"
#include "gpg/MemBufferStream.h"
#include "gpg/Zlib.h"
#include <algorithm>
#include <cstring>
#include <mutex>
#include <utility>

namespace Moho {
namespace {
using gpg::Stream;
namespace z = gpg::zlib;

uint16_t Word(const char* p) {
    return uint16_t(uint8_t(p[0]) | uint16_t(uint8_t(p[1])) << 8);
}
uint32_t DWord(const char* p) { return Word(p) | uint32_t(Word(p+2)) << 16; }
bool ReadBytes(Stream& stream, char* data, unsigned length) {
    return stream.ReadBlock(data,length) == length;
}
bool ReadWord(Stream& stream,uint16_t& value) {                                  // 0x48c610
    char bytes[2];
    if (!ReadBytes(stream,bytes,2)) return false;
    value=Word(bytes);
    return true;
}
} // namespace

ZipArchive::ZipArchive(StreamPtr stream) : mStream(std::move(stream)) { Scan(); } // 0x489600
ZipArchive::ZipArchive(std::string path, Reopen open)
    : mPath(std::move(path)), mReopen(open) { Scan(); }
ZipArchive::StreamPtr ZipArchive::OpenSource() const {
    return mPath.empty() ? mStream : (mReopen ? mReopen(mPath.c_str()) : nullptr);                     // 0x475190
}

unsigned ZipArchive::AcquireStream(const std::string& path) {
    std::lock_guard guard(mSourceLock);
    for (unsigned i=0;i<mSources.size();++i) {
        if (!mSources[i].inUse) {
            mSources[i].inUse=true;
            return i;
        }
    }
    // 0x4894d0 transfers the reopened stream even when the open failed.
    auto stream=mReopen ? mReopen(path.c_str()) : StreamPtr(DISK_Open(path.c_str()));
    mSources.push_back({std::move(stream),true});
    return unsigned(mSources.size()-1);
}

ZipArchive::StreamPtr ZipArchive::GetStream(unsigned index) {
    std::lock_guard guard(mSourceLock);
    return index<mSources.size() && mSources[index].inUse ? mSources[index].stream : nullptr;
}

void ZipArchive::ReleaseStream(unsigned index) {
    std::lock_guard guard(mSourceLock);
    if (index<mSources.size()) mSources[index].inUse=false;
}

bool ZipArchive::Less::operator()(const std::string& a, const std::string& b) const {
    return gpg::CStringLessNoCase{}(a.c_str(),b.c_str());
}
int ZipArchive::Find(const std::string& name) const {
    auto it = mByName.find(name);
    return it == mByName.end() ? -1 : int(it->second);
}

void ZipArchive::Scan() {                                                        // 0x489710
    auto stream = OpenSource();
    if (!stream) return;
    const int64_t length = stream->VirtSeek(Stream::ModeReceive,Stream::OriginEnd,0);
    if (length < 22) return;
    mLength = uint64_t(length);
    const unsigned size = unsigned((std::min)(length,int64_t(0x10016)));
    std::vector<char> tail(size);
    stream->VirtSeek(Stream::ModeReceive,Stream::OriginEnd,-int64_t(size));
    if (!ReadBytes(*stream,tail.data(),size)) return;
    int end = int(size)-4;
    while (end >= 0 && DWord(tail.data()+end) != 0x06054b50) --end;
    if (end < 0 || unsigned(end)+22 > size) return;
    const char* record = tail.data()+end;
    if (Word(record+4) || Word(record+6) || Word(record+8)!=Word(record+10)) return;
    const unsigned count = Word(record+10);
    uint64_t offset = DWord(record+16);
    if (offset > mLength) return;
    stream->VirtSeek(Stream::ModeReceive,Stream::OriginBegin,offset);
    mEntries.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        char header[46];
        if (offset+sizeof header > mLength || !ReadBytes(*stream,header,sizeof header) ||
            DWord(header)!=0x02014b50) return;
        SZipLocalFileHeader h{Word(header+8),Word(header+10),Word(header+12),Word(header+14),
                              DWord(header+20),DWord(header+24),{},DWord(header+42),~0u};
        auto nameLength = Word(header+28);
        unsigned skip = Word(header+30)+Word(header+32);
        offset += sizeof header + nameLength + skip;
        if (offset > mLength) return;
        h.name.resize(nameLength);
        if (!ReadBytes(*stream,h.name.data(),nameLength)) return;
        stream->VirtSeek(Stream::ModeReceive,Stream::OriginCurrent,skip);
        if (h.flags & 8) {
            gpg::LOG_Printf("%s: local file header for %s uses a data descriptor -- feature unsupported, skipping rest of file.",
                            mPath.c_str(),h.name.c_str());
            // Despite the diagnostic the x86 loop continues to the next entry.
            continue;
        }
        if (!mByName.emplace(h.name,Count()).second)
            gpg::LOG_Printf("%s: duplicate entries for %s.",mPath.c_str(),h.name.c_str());
        mEntries.push_back({std::move(h),{}});
    }
}

bool ZipArchive::SeekData(Stream& stream, SZipLocalFileHeader& h) {                // 0x48a0c0
    if (h.localOffset == ~0u) return false;
    if (h.dataOffset == ~0u) {
        if (uint64_t(h.localOffset)+30 > mLength) return false;
        stream.VirtSeek(Stream::ModeReceive,Stream::OriginBegin,h.localOffset);
        uint32_t signature;
        if (!stream.ReadUInt32(signature) || signature!=0x04034b50) {
            h.localOffset = ~0u;
            return false;
        }
        stream.VirtSeek(Stream::ModeReceive,Stream::OriginCurrent,22);
        uint16_t name,extra;
        if (!ReadWord(stream,name) || !ReadWord(stream,extra)) return false;
        if (uint64_t(h.localOffset)+30+name+extra > mLength) return false;
        auto data=stream.VirtSeek(Stream::ModeReceive,Stream::OriginCurrent,name+extra); // 0x48d770
        if (data<0 || data>=UINT32_MAX || uint64_t(data)>mLength) return false;
        h.dataOffset=uint32_t(data);
        return true;
    }
    stream.VirtSeek(Stream::ModeReceive,Stream::OriginBegin,h.dataOffset);
    return true;
}

gpg::MemBuffer<const char> ZipArchive::Read(unsigned index) {                   // 0x48a480
    if (index >= Count()) return {};
    auto& entry = mEntries[index];
    auto& h = entry.header;
    if (auto data = entry.bytes.lock()) return {data,data.get(),data.get()+h.size};
    auto stream = OpenSource();
    if (!stream || !SeekData(*stream,h)) return {};
    if (h.method != 0 && h.method != 8) {
        gpg::LOG_Printf("%s(%s): unsupported compression method %d",mPath.c_str(),h.name.c_str(),int(h.method));
        return {};
    }
    unsigned length = h.method ? h.compressedSize : h.size;
    if (uint64_t(h.dataOffset)+length > mLength) return {};
    // A deflate length code produces at most 258 bytes per length/distance
    // pair. An impossible advertised size should never drive an allocation.
    if (h.method == 8 && uint64_t(h.size) > uint64_t(length)*1032) return {};
    auto data = gpg::AllocMemBuffer(length);
    if (!ReadBytes(*stream,data.mBegin,length)) return {};
    if (h.method == 8) {
        z::State state{};
        state.in = reinterpret_cast<const uint8_t*>(data.mBegin);
        state.availableIn = length;
        auto decoded = gpg::AllocMemBuffer(h.size);
        state.out = reinterpret_cast<uint8_t*>(decoded.mBegin);
        state.availableOut = h.size;
        if (z::inflateInit2_(&state,-15,z::zlibVersion(),sizeof state)) {
            gpg::LOG_Printf("%s(%s): inflateInit2 failed",mPath.c_str(),h.name.c_str());
            return {};
        }
        int status = z::inflate(&state,4);
        z::inflateEnd(&state);
        if (status != 1) {
            gpg::LOG_Printf("%s(%s): inflate failed (err=%d)",mPath.c_str(),h.name.c_str(),status);
            return {};
        }
        if (state.totalOut != h.size) return {};
        data = std::move(decoded);
    }
    entry.bytes = data.mData;
    return data;
}
gpg::MemBuffer<char> ZipArchive::Copy(unsigned index) {                         // 0x48aaf0
    auto bytes = Read(index);
    return gpg::CopyMemBuffer(bytes.mBegin,unsigned(bytes.Size()));
}

std::unique_ptr<gpg::Stream> ZipArchive::Open(unsigned index) {                  // 0x48a1b0
    auto data = Read(index);
    if (!data.mBegin) return {};
    return std::make_unique<gpg::MemBufferStream>(data);
}
std::unique_ptr<gpg::Stream> ZipArchive::Open(const std::string& name) {         // 0x48ac20
    int index = Find(name);
    return index < 0 ? nullptr : Open(unsigned(index));
}

} // namespace Moho
