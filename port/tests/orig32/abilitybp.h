#pragma once
#include "abilitytypes.h"
#include "game_rules.h"

namespace ability32 {
inline U RegisterAbility() {
    RegisterTypes();
    rules32::RegisterRules();
    for (U a:{0x10655e0u,0x1065600u,0x1068310u,0x1068330u,0x1068360u}) Call(a);
    auto t=Lookup(0x15342b4);
    Check(t==0x18d04d8 && Word(t+8)==0x378);
    Call(0xb661b0);
    Check(Word(t+0x10)==0x547f10 && Word(t+0x18)==0x548080 && Word(t+0x50)==0x54bb30);
    return t;
}
struct alignas(8) Ability {
    Blueprint base;
    U rules;
    stats32::Text resourceId;
    unsigned char rest[0x378-0x80];
    void Init(Spec& spec,const std::string& name) {
        reftest::Text text;
        text.assign(name.c_str(),name.size());
        Check(Call(0x547150,{},{P(this),P(&spec),P(&text)})==P(this));
    }
};
static_assert(sizeof(Ability)==0x378);
} // namespace ability32
