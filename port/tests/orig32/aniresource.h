#pragma once
#include "bvser.h"
#include "batchtex.h"
#include "engine_stats.h"
#include "../aniresource_fixture.h"
#include <cstring>

namespace ani32 {
using namespace anires;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using Ref=batch32::Shared<void>;
struct Factory { U table,type,preload; };
inline U manager=0,disk[23]{},vfsSlots[5]{},*vfs=vfsSlots;
inline Factory* active=nullptr;
inline std::string group;
inline U prefetchType=0;
static void __cdecl Once(U,U) {}
static void __thiscall Register(void* host,Factory* f) {
    Check(!active && f->table==0x1346538 && host==&manager);
    active=f;
}
static void __stdcall Unregister(Factory* f) {
    Check(active==f && f->table==0x1346538);
    active=nullptr;
}
static stats32::Text* __thiscall ToVirtual(void*,stats32::Text* out,const char* path) {
    auto name=Virtual(path);
    *out={};
    out->capacity=15;
    Call(0x405770,{0,P(out)},{P(name.data()),U(name.size())});
    return out;
}
extern "C" __attribute__((used)) U __cdecl AniGet(U out,const char* name,U watcher,U type) {
    Check(active && !watcher && active->type==type);
    auto path=Resolve(name);
    return Call(Slot(P(active),1),{0,P(active)},{out,P(path.c_str()),type});
}
static __attribute__((naked)) void GetResource() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _AniGet\n\taddl $16,%esp\n\tret");
}
extern "C" __attribute__((used)) U __cdecl AniRead(U out,const char* path) {
    Read(path);
    return Call(0xb5abb0,{0,U(input->size())},{out,P(input->data())});
}
static __attribute__((naked)) void ReadView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _AniRead\n\taddl $8,%esp\n\tret");
}
extern "C" __attribute__((used)) void __cdecl AniGroup(const char* name,U type) {
    group=name;
    prefetchType=type;
}
static __attribute__((naked)) void PrefetchView() {
    asm volatile("pushl 4(%esp)\n\tpushl %edx\n\tcall _AniGroup\n\taddl $8,%esp\n\tret");
}
inline void Setup() {
    bvser32::Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x4d6570,reinterpret_cast<void*>(Register));
    HookJump(0x4d6640,reinterpret_cast<void*>(Unregister));
    HookJump(0x4d86c0,reinterpret_cast<void*>(GetResource));
    HookJump(0x475220,reinterpret_cast<void*>(ReadView));
    HookJump(0x4d15c0,reinterpret_cast<void*>(PrefetchView));
    vfsSlots[4]=P(reinterpret_cast<void*>(ToVirtual));
    disk[22]=P(&vfs);
    Word(0x18ca488)=P(disk);
    Word(0x18ca4b4)=P(&manager);
}
inline void Metadata(U t,U size,U drop) {
    Check(Word(t+8)==size && Word(t+0x10) && Word(t+0x18) && Word(t+0x50));
    std::printf("%s %u\n",reinterpret_cast<char*>(Call(Slot(t,3),{0,t})),Word(t+12));
    for (int pass=0;pass<2;++pass) {
        U copy[25]{};
        Call(0xb5cb00,{0,P(copy)});
        copy[0]=Word(t);
        Call(Slot(t,9),{0,P(copy)});
        if (pass) Call(drop,{0,0,0,0,P(copy)});
        else Call(Slot(t,2),{0,P(copy)},{0});
        Check(copy[0]==0x131f4a4);
    }
}
inline void Write(bvser32::Writer& out,U object,U type) {
    U ref[]={object,type};
    Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),3,0});
}
inline U ReadAlias(bvser32::Reader& in,U type) {
    U p=Call(0xb66610,{},{P(&in),0});
    Check(Call(0xb66610,{},{P(&in),0})==p);
    Check(Word(p+4)==type && Word(p+16)==3 && Word(p)==Word(p+8));
    if (Word(p)) Check(Word(p+12) && Word(Word(p+12)+4)==1);
    Check(!Word(Call(0xb66610,{},{P(&in),0})));
    return Word(p);
}
} // namespace ani32
