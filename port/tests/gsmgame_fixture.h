#pragma once
#include "gsmplayer_fixture.h"
#include <algorithm>
#include <set>
#include <utility>

namespace gsmgame {
using gsmplayer::Bits;
using gsmplayer::Check;
using gsmplayer::Name;
using gsmplayer::U;

using Players=std::vector<std::pair<unsigned char,U>>;
inline Players Entries(U i,bool existing=false) {
    Players out;
    if (existing) out.emplace_back(0xff,60000+i);
    for (U j=0;j<((7*i+5)%11);++j) {
        constexpr unsigned char keys[]{255,0,32,129,32,2};
        out.emplace_back(keys[(j+3*i)%6],i*11+j);
    }
    return out;
}
inline Players Sorted(U i,bool existing=false) {
    auto values=Entries(i,existing);
    std::stable_sort(values.begin(),values.end(),[](auto a,auto b) { return a.first<b.first; });
    return values;
}
inline std::set<std::string> Options(U i) {
    std::set<std::string> result;
    for (U j=0;j<i%13;++j) result.insert(Name(i,j%9));
    return result;
}

template<class F> void Fields(U i,F field) {
    field(0x00,gsmplayer::PlayerId(i+0x00),[](auto& x) -> auto& { return x.mId; });
    field(0x08,gsmplayer::PlayerId(i+0x08),[](auto& x) -> auto& { return x.mUnknown08; });
    field(0x14,Bits(i,0x14),[](auto& x) -> auto& { return x.mUnknown14; });
    field(0x24,static_cast<unsigned char>(Bits(i,0x24)>>11),[](auto& x) -> auto& { return x.mUnknown24; });
    field(0x25,static_cast<unsigned char>(Bits(i,0x25)>>11),[](auto& x) -> auto& { return x.mUnknown25; });
    field(0x28,Bits(i,0x28),[](auto& x) -> auto& { return x.mUnknown28; });
    field(0x38,static_cast<unsigned long long>(gsmplayer::PlayerId(i+56)),[](auto& x) -> auto& { return x.mUnknown38; });
    field(0x40,Bits(i,0x40),[](auto& x) -> auto& { return x.mUnknown40; });
    field(0x44,static_cast<unsigned short>(Bits(i,0x44)>>9),[](auto& x) -> auto& { return x.mUnknown44; });
    field(0x48,Name(i,0x48),[](auto& x) -> auto& { return x.mUnknown48; });
    field(0x64,Name(i,0x64),[](auto& x) -> auto& { return x.mUnknown64; });
    field(0x80,static_cast<unsigned char>(Bits(i,0x80)>>11),[](auto& x) -> auto& { return x.mUnknown80; });
    field(0x84,Name(i,0x84),[](auto& x) -> auto& { return x.mUnknown84; });
    field(0xa0,Name(i,0xa0),[](auto& x) -> auto& { return x.mVictory; });
    field(0xbc,Bits(i,0xbc),[](auto& x) -> auto& { return x.mUnknownBC; });
    field(0xc0,Bits(i,0xc0),[](auto& x) -> auto& { return x.mUnknownC0; });
    field(0xd0,bool(Bits(i,0xd0) & (1u<<5)),[](auto& x) -> auto& { return x.mUnknownD0; });
    field(0xd4,int(Bits(i,0xd4)),[](auto& x) -> auto& { return x.mUnknownD4; });
    field(0xd8,int(Bits(i,0xd8)),[](auto& x) -> auto& { return x.mUnknownD8; });
    field(0xdc,bool(Bits(i,0xdc) & (1u<<17)),[](auto& x) -> auto& { return x.mUnknownDC; });
    field(0xdd,bool(Bits(i,0xdd) & (1u<<1)),[](auto& x) -> auto& { return x.mUnknownDD; });
    field(0xe0,Name(i,0xe0),[](auto& x) -> auto& { return x.mSpawn; });
    field(0xfc,int(Bits(i,0xfc)),[](auto& x) -> auto& { return x.mUnitCap; });
    field(0x100,Name(i,0x100),[](auto& x) -> auto& { return x.mUnknown100; });
    field(0x11c,Name(i,0x11c),[](auto& x) -> auto& { return x.mUnknown11C; });
    field(0x138,Name(i,0x138),[](auto& x) -> auto& { return x.mUnknown138; });
    field(0x154,bool(Bits(i,0x154) & (1u<<1)),[](auto& x) -> auto& { return x.mUnknown154; });
    field(0x158,int(Bits(i,0x158)),[](auto& x) -> auto& { return x.mUnknown158; });
    field(0x15c,bool(Bits(i,0x15c) & (1u<<9)),[](auto& x) -> auto& { return x.mUnknown15C; });
    field(0x160,Name(i,0x160),[](auto& x) -> auto& { return x.mUnknown160; });
    field(0x17c,bool(Bits(i,0x17c) & (1u<<7)),[](auto& x) -> auto& { return x.mUnknown17C; });
    field(0x180,Name(i,0x180),[](auto& x) -> auto& { return x.mUnknown180; });
    field(0x19c,bool(Bits(i,0x19c) & (1u<<5)),[](auto& x) -> auto& { return x.mUnknown19C; });
    field(0x1a4,bool(Bits(i,0x1a4) & (1u<<13)),[](auto& x) -> auto& { return x.mUnknown1A4; });
    field(0x1a5,bool(Bits(i,0x1a5) & (1u<<14)),[](auto& x) -> auto& { return x.mUnknown1A5; });
    field(0x1a8,float(int(Bits(i,0x1a8)%999)-500)*0.125f,[](auto& x) -> auto& { return x.mUnknown1A8; });
    field(0x1ac,float(int(Bits(i,0x1ac)%999)-500)*0.125f,[](auto& x) -> auto& { return x.mUnknown1AC; });
    field(0x1b4,bool(Bits(i,0x1b4) & (1u<<12)),[](auto& x) -> auto& { return x.mUnknown1B4; });
    field(0x1b5,bool(Bits(i,0x1b5) & (1u<<13)),[](auto& x) -> auto& { return x.mUnknown1B5; });
    field(0x1b6,bool(Bits(i,0x1b6) & (1u<<14)),[](auto& x) -> auto& { return x.mUnknown1B6; });
}
} // namespace gsmgame
