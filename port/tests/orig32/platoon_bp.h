#pragma once
#include "blueprint_types.h"
#include "game_rules.h"
#include <cstdarg>

namespace platoon32 {
using namespace bptest;
inline U platoon,squad,squads;
inline int __cdecl Format(char* dst,U size,const char* format,va_list args) {
    return _vsnprintf(dst,size,format,args);
}
inline void Prepare() {
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
    for (U fn:{0x1068f40u,0x1068f60u,0x1068f80u,0x1068fb0u,0x1068ff0u}) Call(fn);
    platoon=Lookup(0x15374dc);
    squad=Lookup(0x15374bc);
    squads=Lookup(0x1537508);
    Check(platoon && squad && squads && Word(platoon+8)==0x70 && Word(squad+8)==0x5c);
    Call(0xb661b0);
    Check(Word(platoon+0x10)==0x575f20 && Word(platoon+0x18)==0x576090 && Word(platoon+0x50)==0x577270);
}
inline void Shutdown() {
    for (U fn:{0x109f720u,0x109f6f0u,0x109f6c0u,0x109f690u,0x109f630u,0x109f5d0u}) Call(fn);
}
struct Object {
    Blueprint base;
    U vector[4];
    void Init(Spec& spec) {
        reftest::Text name;
        name.assign("initial",7);
        Check(Call(0x575cf0,{0,P(&name)},{P(this),P(&spec)})==P(this));
        Check(base.spec==&spec && base.id.size==7 && !vector[1] && !vector[2] && !vector[3]);
    }
};
static_assert(sizeof(Object)==0x70);
inline U Create(U type,rules32::Rules& rules) {
    Check(type==platoon);
    auto* p=static_cast<Object*>(std::calloc(1,sizeof(Object)));
    p->Init(rules);
    return P(p);
}
} // namespace platoon32
