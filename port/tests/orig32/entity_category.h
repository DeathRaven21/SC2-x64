#pragma once
#include "game_rules.h"

namespace category32 {
using namespace blueprint32;
// Requires blueprint32::Register and rules32::RegisterRules first.
inline U RegisterCategory() {
    for (U f:{0x401020,0x401170,0x4022f0,0x106a350,0x106a370,0x106b370,0xb661b0}) Call(f);
    auto type=Lookup(0x1539198),helper=Lookup(0x153b164);
    Check(type==0x18d4160 && Word(type+8)==40 && Word(type+12)==1);
    Check(Word(type+20)==0x607330 && Word(type+28)==0x6073b0);
    Check(helper==0x18d3378 && Word(helper+8)==4);
    Check(Word(helper+20)==0x5b7980 && Word(helper+28)==0x5b7950);
    return type;
}
struct alignas(8) Category {
    U helper,pad,first,unused;
    U *begin,*end,*cap,*original;
    U small[2];
    void Init() { Check(Call(0x590a80,{0,P(this)})==P(this)); }
    void Reset() { Call(0x590a40,{0,P(this)}); }
    bool Add(U ordinal) {
        Blueprint dummy{};
        dummy.ordinal=int(ordinal);
        U result[4]{};
        Check(Call(0x606e10,{0,P(&dummy)},{P(this),P(result)})==P(result));
        Check(result[0]==helper && result[1]==P(&first) && result[2]==ordinal);
        U copy[4]{};
        Call(0x608390,{P(copy)},{result[0],result[1],result[2],result[3]});
        for (int i=0;i<4;++i) Check(result[i]==copy[i]);
        return bool(result[3]);
    }
};
static_assert(sizeof(Category)==40);
} // namespace category32
