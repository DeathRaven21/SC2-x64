#pragma once
#include "blueprint_types.h"
#include "game_rules.h"

namespace costume32 {
using namespace bptest;
inline U types[2],elements[2],vectors[2];
inline void SetupTypes() {
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0x1066fe0,0x1068a30,0x1068a50,0x1068a60,0x1068a80,0x1068aa0,0x1068ad0,
              0x1068b10,0x1068b30,0x1068b50,0x1068b80,0x1068bc0,0x1068be0,0xb661b0}) Call(f);
    types[0]=Lookup(0x153698c);
    types[1]=Lookup(0x15369ec);
    elements[0]=Lookup(0x1536958);
    elements[1]=Lookup(0x15369b8);
    vectors[0]=Lookup(0x1536a20);
    vectors[1]=Lookup(0x1536aa0);
    Check(Word(types[0]+0x10)==0x5613a0 && Word(types[1]+0x10)==0x561b50);
    Check(Word(types[0]+0x18)==0x561510 && Word(types[1]+0x18)==0x561cc0);
}
inline void ShutdownTypes() {
    for (auto* group:{types,elements,vectors}) for (unsigned i=0;i<2;++i) ReleaseType(group[i]);
    for (U f:{0x109ed70,0x109edd0,0x109ed10,0x109ed40,0x109ece0,0x109ecb0,0x109ec50,
              0x109ebf0,0x109ebc0,0x109eb90,0x109eb30,0x109ead0,0x109eab0,0x109ea20,0x109ea50}) Call(f);
}
inline void Init(U obj,U type,Spec& spec) {
    reftest::Text id;
    id.assign("initial",7);
    Check(Call(type==types[1] ? 0x561db0 : 0x561600,{0,P(&id)},{obj,P(&spec)})==obj);
}
inline U Make(U type,rules32::Rules& rules) {
    U obj=P(std::calloc(1,Word(type+8)));
    Init(obj,type,rules);
    return obj;
}
} // namespace costume32
