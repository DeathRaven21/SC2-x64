#pragma once
#include "gsmgame_fixture.h"
#include "gsmmsg_fixture.h"
#include <type_traits>

namespace gsmgamewire {
using gsmplayer::Bits;
using gsmplayer::Check;
using gsmplayer::Dump;
using gsmplayer::U;

template<class F> void Settings(U i,F field) {
    gsmgame::Fields(i,[&](U offset,auto value,auto member) {
        if constexpr (std::is_same_v<decltype(value),std::string>)
            value=gsmplayer::PacketString(i,offset);
        field(offset,value,member);
    });
    field(0x10,bool(i&1),[](auto& g)->auto& { return g.mUnknown10; });
    field(0x2c,Bits(i,0x2c),[](auto& g)->auto& { return g.mUnknown2C; });
    field(0x30,Bits(i,0x30),[](auto& g)->auto& { return g.mUnknown30; });
    field(0xd1,bool(i&2),[](auto& g)->auto& { return g.mUnknownD1; });
    field(0x1a0,Bits(i,0x1a0),[](auto& g)->auto& { return g.mUnknown1A0; });
    field(0x1b0,float(int(Bits(i,0x1b0)%65536)-32768)/8.f,[](auto& g)->auto& { return g.mUnknown1B0; });
    field(0x1b7,bool(i&8),[](auto& g)->auto& { return g.mUnknown1B7; });
}
inline std::set<std::string> Options(U i) {
    std::set<std::string> out;
    for (auto& key:gsmgame::Options(i)) out.emplace(key.c_str());
    if (i==1) for (U j=0;j<250;++j) out.insert("slot"+std::to_string(j));
    return out;
}
inline unsigned char Slot(U j) { return j%5 ? static_cast<unsigned char>(j%3):255; }
inline void Keys(U count,unsigned long long omitted) {
    std::printf("%u:%llu",count,omitted);
}
} // namespace gsmgamewire
