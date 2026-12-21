#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace gsmplayer {
using anires::Check;
using anires::U;
inline U Bits(U i,U offset) {
    return ((i+11)*0x9e3779b9u ^ (offset+1)*0x85ebca6bu)+offset*i;
}
inline std::string Name(U i,U offset) {
    auto value=Bits(i,offset);
    std::string out((value>>8)%42,char('a'+value%26));
    if (value&1) out.append("\0data",5);
    return out;
}
inline long long PlayerId(U i) {
    return static_cast<long long>((std::uint64_t(Bits(i,0))<<32)|Bits(i,1));
}

template<class F> void Fields(U i,F field) {
    field(0x00,PlayerId(i),[](auto& x) -> auto& { return x.mId; });
    field(0x0c,float(int(Bits(i,0x0c)%999)-500)*0.125f,[](auto& x) -> auto& { return x.mUnknown0C; });
    field(0x10,Bits(i,0x10),[](auto& x) -> auto& { return x.mUnknown10; });
    field(0x14,int(Bits(i,0x14)),[](auto& x) -> auto& { return x.mUnknown14; });
    field(0x18,int(Bits(i,0x18)),[](auto& x) -> auto& { return x.mUnknown18; });
    field(0x1c,int(Bits(i,0x1c)),[](auto& x) -> auto& { return x.mUnknown1C; });
    field(0x20,int(Bits(i,0x20)),[](auto& x) -> auto& { return x.mUnknown20; });
    field(0x24,int(Bits(i,0x24)),[](auto& x) -> auto& { return x.mUnknown24; });
    field(0x28,static_cast<unsigned char>(Bits(i,0x28)>>11),[](auto& x) -> auto& { return x.mUnknown28; });
    field(0x29,static_cast<unsigned char>(Bits(i,0x29)>>11),[](auto& x) -> auto& { return x.mUnknown29; });
    field(0x2a,bool(Bits(i,0x2a) & (1u<<9)),[](auto& x) -> auto& { return x.mUnknown2A; });
    field(0x2b,bool(Bits(i,0x2b) & (1u<<10)),[](auto& x) -> auto& { return x.mUnknown2B; });
    field(0x2c,bool(Bits(i,0x2c) & (1u<<0)),[](auto& x) -> auto& { return x.mUnknown2C; });
    field(0x2d,bool(Bits(i,0x2d) & (1u<<1)),[](auto& x) -> auto& { return x.mUnknown2D; });
    field(0x2e,bool(Bits(i,0x2e) & (1u<<2)),[](auto& x) -> auto& { return x.mUnknown2E; });
    field(0x30,Bits(i,0x30),[](auto& x) -> auto& { return x.mUnknown30; });
    field(0x34,bool(Bits(i,0x34) & (1u<<8)),[](auto& x) -> auto& { return x.mUnknown34; });
    field(0x35,static_cast<unsigned char>(Bits(i,0x35)>>11),[](auto& x) -> auto& { return x.mUnknown35; });
    field(0x36,bool(Bits(i,0x36) & (1u<<10)),[](auto& x) -> auto& { return x.mUnknown36; });
    field(0x38,float(int(Bits(i,0x38)%999)-500)*0.125f,[](auto& x) -> auto& { return x.mUnknown38; });
    field(0x40,Name(i,0x40),[](auto& x) -> auto& { return x.mUnknown40; });
    field(0x5c,Name(i,0x5c),[](auto& x) -> auto& { return x.mUnknown5C; });
    field(0x78,Name(i,0x78),[](auto& x) -> auto& { return x.mDifficulty; });
}
} // namespace gsmplayer
