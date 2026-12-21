#pragma once
#include "entity_category.h"
#include "blueprint_types.h"

namespace skirmish32 {
using namespace blueprint32;
constexpr U descriptors[]={0x15388f8,0x153897c,0x1538a04,0x1538a90,0x1538abc,0x1538ae8};
constexpr U sizes[]={0xe0,0x20,0x68,0x28,0x14,8};

inline void RegisterTypes() {
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0x1067a50,0x1067a70,0x1067c90,0x1067cb0,0x1068a30}) Call(f);
    for (U f=0x1084120;f<0x1084600;f+=96) {
        Call(f);
        Call(f+32);
    }
    for (U f:{0x10692d0,0x10692e0,0x1069300,0x10694a0,0x10695e0,0x1069600,
              0x1069760,0x1069780,0x10697a0,0xb661b0}) Call(f);
    Check(Word(0x18d1960+0x14)==0x57b9a0 && Word(0x18d1960+0x1c)==0x57b990);
    Check(Word(0x18d1c70+0x14)==0x57d940 && Word(0x18d1c70+0x1c)==0x57d920);
}
struct alignas(8) Condition {
    U vt,pad;
    int kind;
    stats32::Text one,two;
    int i,j;
    float number;
    bool flag;
    stats32::Text category1;
    category32::Category set1;
    stats32::Text category2;
    category32::Category set2;
};
struct Event {
    int event,repeat;
    stats32::Text category;
    stats32::Vector<stats32::Text> strings;
    int rings,threat,kind,alliance;
    stats32::Text resource;
    int minimum,maximum;
};
static_assert(sizeof(Condition)==0xe0 && sizeof(Event)==0x68);

inline void Init(U kind,U p) {
    constexpr U init[]={0x57b6b0,0x57ca40,0x57d640,0x57e6f0,0x57e8a0,0x57ea80};
    if (kind==0 || kind==2) Check(Call(init[kind],{},{p})==p);
    else Check(Call(init[kind],{p,0,0,0,p})==p);
}
inline void Drop(U kind,U p) {
    if (kind==0 || kind==2) Call(Word(Lookup(descriptors[kind])+0x5c),{},{p});
    if (kind==1 && Word(p+24)>=16) Call(0xbbc8a0,{},{Word(p+4)});
    if (kind==3 && Word(p+4)) {
        U type=Lookup(0x1535450);
        U idx=Call(Slot(type,6),{0,type});
        Call(Slot(idx,2),{0,idx},{p,0});
        Call(0xbbc8a0,{},{Word(p+4)});
    }
}
} // namespace skirmish32
