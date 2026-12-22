#include "GSMPlayerMessage.h"
#include "gpg/Stream.h"
#include <cstdint>
#include <utility>

namespace Moho {
namespace {
// +0x14 and +0x5c retain their constructor defaults. The session map and
// both transient flags are present even when the other fields are empty.
template<class Player,class Field>
bool Prefix(Player& p,Field field) {
    return field(p.mId) && field(p.mUnknown08) && field(p.mUnknown0C)
        && field(p.mUnknown10) && field(p.mUnknown40)
        && field(p.mUnknown28) && field(p.mUnknown29)
        && field(p.mUnknown2A) && field(p.mUnknown2B)
        && field(p.mUnknown18) && field(p.mUnknown30)
        && field(p.mUnknown1C) && field(p.mUnknown20) && field(p.mUnknown24)
        && field(p.mUnknown2C) && field(p.mUnknown2D) && field(p.mUnknown2E)
        && field(p.mDifficulty) && field(p.mUnknown34) && field(p.mUnknown35)
        && field(p.mUnknown36) && field(p.mUnknown38);
}
struct Writer {
    gpg::Stream& stream;
    template<class T> bool operator()(const T& value) const {
        return stream.WriteBlock(reinterpret_cast<const char*>(&value),sizeof value);
    }
    bool operator()(const std::string& s) const {
        return s.size()<UINT32_MAX && stream.WriteBlock(s.c_str(),unsigned(s.size()+1));
    }
};
struct Reader {
    gpg::Stream& stream;
    template<class T> bool operator()(T& value) const {
        return stream.ReadBlock(reinterpret_cast<char*>(&value),sizeof value)==sizeof value;
    }
    bool operator()(bool& value) const {
        std::uint8_t byte;
        if (!stream.ReadUInt8(byte)) return false;
        value=byte!=0;
        return true;
    }
    bool operator()(std::string& s) const {
        s=stream.ReadCString();
        return true; // The mandatory fields after each string detect short packets.
    }
};
} // namespace

bool WriteGSMPlayerData(gpg::Stream& stream,const GSMPlayerData& p) {
    Writer write{stream};
    if (!Prefix(p,write) || !write(std::uint32_t(p.mUnknown94.size()))) return false;
    for (auto& pair:p.mUnknown94)
        if (!write(pair.first) || !write(pair.second)) return false;
    return write(p.mUnknown3C);
}

bool ReadGSMPlayerData(gpg::Stream& stream,GSMPlayerData& result) {
    Reader read{stream};
    GSMPlayerData p;
    std::int32_t count;
    if (!Prefix(p,read) || !read(count)) return false;
    for (std::int32_t i=0;i<count;++i) {
        std::string key,value;
        if (!read(key) || !read(value)) return false;
        p.mUnknown94[std::move(key)]=std::move(value);
    }
    if (!read(p.mUnknown3C)) return false;
    result=std::move(p);
    return true;
}
} // namespace Moho
