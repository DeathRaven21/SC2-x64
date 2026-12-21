#pragma once
#include "blueprint_types.h"
#include "game_rules.h"
namespace mesh32 {
using namespace bptest;
inline U mesh,types[3],vectors[3];
inline void SetupTypes() {
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0x1068de0,0x1068e00,0x1068e20,0x1068e40,0x1068e60,0x1068e90,
              0x1068ed0,0x1068ef0,0x1068f10,0x1068f30,0xb661b0}) Call(f);
    mesh=Lookup(0x15371cc);
    for (unsigned i=0;i<3;++i) {
        types[i]=Lookup(0x153714c+0x2c*i);
        vectors[i]=Lookup(0x15371f0+0x70*i);
    }
    Check(Word(mesh+0x10)==0x56d880 && Word(mesh+0x18)==0x56d9f0 && Word(mesh+0x50)==0x571070);
}
inline void ShutdownTypes() {
    ReleaseType(mesh);
    for (auto t:types) ReleaseType(t);
    for (auto t:vectors) ReleaseType(t);
    for (U f:{0x109f5b0,0x109f490,0x109f4f0,0x109f550,0x109f400,0x109f430,0x109f460,
              0x109f3d0,0x109f3a0,0x109f340,0x109f2e0,0x109f280,0x109f220}) Call(f);
}
inline void Init(U obj,Spec& spec) {
    reftest::Text name;
    name.assign("~/mesh_ref",10);
    Check(Call(0x5acd60,{0,P(&name)},{obj,P(&spec)})==obj);
}
inline U Make(U t,rules32::Rules& rules) {
    Check(t==mesh);
    U obj=P(std::calloc(1,Word(t+8)));
    Init(obj,rules);
    return obj;
}
} // namespace mesh32
