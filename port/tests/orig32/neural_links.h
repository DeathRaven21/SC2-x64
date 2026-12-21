#pragma once
#include "neural_archive.h"
#include "../neurallinks_fixture.h"

namespace netlinks32 {
using namespace net32;
inline U mapType,vectorType,networkPtr,idx;

inline void Register() {
    net32::Register();
    for (U f:{0x106cbb0,0x106e580,0xb661b0}) Call(f);
    mapType=Lookup(0x153fd08);
    vectorType=Lookup(0x1543378);
    networkPtr=Call(0x634880);
    idx=Call(Slot(vectorType,6),{0,vectorType});
    Require(mapType && vectorType && networkPtr && idx);
}
inline void Finish() {
    for (U f:{0x10a62c0,0x10a50c0,0x10a5030}) Call(f);
    net32::Finish();
}

struct Key {
    U data[7]{0,0,0,0,0,0,15};
    explicit Key(const std::string& name) { squad32::Text(P(data),name); }
    ~Key() { if (data[6]>=16) Call(0xbbc8a0,{},{data[1]}); }
    U& At(U map) { return Word(Call(0x630c10,{0,P(data)},{map})); }
};
} // namespace netlinks32