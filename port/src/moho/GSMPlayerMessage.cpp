#include "GSMPlayerMessage.h"
#include "GSMMessageFields.h"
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
} // namespace

bool WriteGSMPlayerData(gpg::Stream& stream,const GSMPlayerData& p) {
    gsm_message::Writer write{stream};
    if (!Prefix(p,write) || !write(std::uint32_t(p.mUnknown94.size()))) return false;
    for (auto& pair:p.mUnknown94)
        if (!write(pair.first) || !write(pair.second)) return false;
    return write(p.mUnknown3C);
}

bool ReadGSMPlayerData(gpg::Stream& stream,GSMPlayerData& result) {
    gsm_message::Reader read{stream};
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
