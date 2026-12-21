#pragma once
#include "blueprint_types.h"
#include "../decalinfo_fixture.h"

namespace decalinfo {
using namespace bvser32;

inline void Assign(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.data()),U(s.size())});
}
inline std::string String(U p) {
    auto& s=*reinterpret_cast<reftest::Text*>(p);
    return std::string(reftest::Data(s),s.size);
}
inline void Fill(U p,Data d,U j) {
    auto v=d.Value(j);
    std::memcpy(reinterpret_cast<void*>(p),v.pos.data(),12);
    std::memcpy(reinterpret_cast<void*>(p+12),v.size.data(),12);
    std::memcpy(reinterpret_cast<void*>(p+24),v.rotation.data(),12);
    Assign(p+0x24,v.texture);
    Assign(p+0x40,v.secondary);
    Assign(p+0x68,v.type);
    Word(p+0x5c)=v.limited;
    Word(p+0x60)=decal::Bits(v.lod);
    Word(p+0x64)=v.expiry;
    Word(p+0x84)=d.Id(j);
    Word(p+0x88)=v.owner;
    Word(p+0x8c)=v.order;
}
inline void Verify(U p,Data d,U j) {
    auto v=d.Value(j);
    Check(!std::memcmp(reinterpret_cast<void*>(p),v.pos.data(),12));
    Check(!std::memcmp(reinterpret_cast<void*>(p+12),v.size.data(),12));
    Check(!std::memcmp(reinterpret_cast<void*>(p+24),v.rotation.data(),12));
    Check(String(p+0x24)==v.texture && String(p+0x40)==v.secondary && String(p+0x68)==v.type);
    Check(Word(p+0x60)==decal::Bits(v.lod) && (Word(p+0x5c)&255)==U(v.limited) && Word(p+0x64)==v.expiry);
    Check(Word(p+0x84)==d.Id(j) && Word(p+0x88)==v.owner);
}
struct Info {
    U words[36]{};
    Info() { Check(Call(0x8b7260,{0,0,0,0,P(words)})==P(words)); }
    ~Info() { Call(0x756ac0,{P(words)}); }
};
inline void RegisterInfo() {
    for (U f:{0x10812f0,0x1081310,0x1081430}) Call(f);
}
} // namespace decalinfo
