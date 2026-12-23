#include "AudioBank.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

namespace Moho::audio {
namespace {
using Byte=unsigned char;

uint16_t Word(const Byte* p) {
    return uint16_t(p[0]) | (uint16_t(p[1])<<8);
}

uint32_t Dword(const Byte* p) {
    return Word(p) | (uint32_t(Word(p+2))<<16);
}

// Use only the full PC headers and PCM16 layout present in the game.
// In particular a sample sharing the previous wave does not advance the
// data offset, so it must never fall through to the normal wave reader.
bool ParseSample(const Byte* p,BankSample& s) {
    s.name.assign(reinterpret_cast<const char*>(p+2),
                  size_t(std::find(p+2,p+32,Byte(0))-(p+2)));
    s.frames=Dword(p+32);
    s.storedBytes=Dword(p+36);
    s.loopFirst=Dword(p+40);
    s.loopLast=Dword(p+44);
    s.mode=Dword(p+48);
    s.rate=Dword(p+52);
    s.volume=Word(p+56);
    s.pan=int16_t(Word(p+58));
    s.priority=Word(p+60);
    s.channels=Word(p+62);
    constexpr uint32_t allowed=0x80102170u;
    if ((s.mode&~allowed) || !(s.mode&0x10u)) return false;
    if (s.channels!=1 && s.channels!=2) return false;
    if ((s.mode&0x60u)!=(s.channels==2 ? 0x40u : 0x20u)) return false;
    return s.rate && s.rate<=192000 && s.frames && s.loopFirst<=s.loopLast &&
           s.loopLast<s.frames && uint64_t(s.frames)*s.channels*2<=s.storedBytes;
}
} // namespace

bool AudioBank::Open(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    const auto length=file.tellg();
    std::array<Byte,48> head;
    if (length<std::streamoff(head.size())) return false;
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(head.data()),head.size()) ||
        std::memcmp(head.data(),"FSB4",4)!=0 || Dword(&head[16])!=0x40000u ||
        Dword(&head[20])!=0x20u) return false;
    const uint32_t count=Dword(&head[4]),directory=Dword(&head[8]),data=Dword(&head[12]);
    uint64_t offset=head.size()+uint64_t(directory);
    if (!count || count>65536 || directory<80u*count || offset+data!=uint64_t(length)) return false;

    std::vector<BankSample> entries;
    entries.reserve(count);
    std::array<Byte,80> sample;
    uint32_t remaining=directory;
    for (uint32_t i=0;i<count;++i) {
        if (remaining<sample.size() ||
            !file.read(reinterpret_cast<char*>(sample.data()),sample.size())) return false;
        const auto size=Word(sample.data());
        if (size<sample.size() || size>remaining) return false;
        remaining-=size;
        if (size>sample.size() && !file.seekg(size-sample.size(),std::ios::cur)) return false;
        auto& s=entries.emplace_back();
        if (!ParseSample(sample.data(),s) || s.storedBytes>uint64_t(length)-offset) return false;
        s.offset=offset;
        offset+=s.storedBytes;
    }
    // Some banks pad the end of the directory to a 32-byte boundary.
    if (remaining>=32 || offset!=uint64_t(length)) return false;
    mStream=std::move(file);
    mSamples=std::move(entries);
    return true;
}

bool AudioBank::Read(size_t wave,uint32_t first,uint32_t count,int16_t* out) {
    if (wave>=mSamples.size()) return false;
    const auto& s=mSamples[wave];
    if (first>s.frames || count>s.frames-first) return false;
    if (!count) return true;
    if (!out) return false;
    const uint64_t stride=uint64_t(s.channels)*2;
    mStream.clear();
    mStream.seekg(std::streamoff(s.offset+stride*first));
    return bool(mStream.read(reinterpret_cast<char*>(out),std::streamsize(count*stride)));
}

} // namespace Moho::audio
