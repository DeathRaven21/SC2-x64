#pragma once
#include "blueprint_types.h"
#include "game_rules.h"

namespace vendor32 {
using namespace bptest;
inline U types[3];
inline constexpr U descriptors[]{0x153eb80,0x153ebb0,0x153ebe0};
inline void RegisterVendors() {
    for (U f:{0x106bc70,0x106bc90,0x106bcc0,0x106bd00,0x106bd20,0x106bd50,
              0x106bd90,0x106bdb0,0x106bde0}) Call(f);
}
inline void SetupTypes() {
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    Call(0x1068a30);
    Check(Call(0x622e50)==0x18d4c2c);
    Call(0x621eb0);
    RegisterVendors();
    Call(0xb661b0);
    for (U j=0;j<3;++j) {
        types[j]=Lookup(descriptors[j]);
        Check(Word(types[j]+0x10)==0x621e90+j*0x5b0 && Word(types[j]+0x18)==0x622000+j*0x5b0);
    }
}
inline void Init(U object,U type,Spec& rules) {
    reftest::Text name;
    name.assign("initial",7);
    U ctor=type==types[2] ? 0x622c50 : type==types[1] ? 0x6226a0 : 0x6220f0;
    Check(Call(ctor,{0,P(&name)},{object,P(&rules)})==object);
}
inline U Make(U type,rules32::Rules& rules) {
    U item=P(std::calloc(1,Word(type+8)));
    Init(item,type,rules);
    return item;
}
inline void Shutdown() {
    for (auto t:types) ReleaseType(t);
    for (U f:{0x10a43f0,0x10a43c0,0x10a4360,0x10a4330,0x10a4300,0x10a42a0,
              0x10a4270,0x10a4240,0x10a41e0,0x109ea20}) Call(f);
}
} // namespace vendor32
