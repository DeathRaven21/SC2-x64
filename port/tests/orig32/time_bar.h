#pragma once
#include "orig32.h"
#include "../float_fixture.h"
namespace bartest {
using U=uint32_t;
constexpr U manager=0x18f9da8;
inline U& Word(U p) { return *reinterpret_cast<U*>(p); }
inline void Check(bool result) { if (!result) std::abort(); }
inline int64_t nextTick=0;
inline int64_t __cdecl Tick() { return ++nextTick; }
inline int __cdecl Skip(void*) { return 0; }
inline U thread=0;
inline U __cdecl GetThread(U key) { Check(key==0x1934740); return thread; }
inline void __cdecl SetThread(U key,U deleter,U owner,U value,U cleanup) {
    Check(key==0x1934740 && cleanup==1 && Word(owner+4)==2);
    if (thread) Call(0x519ad0,{0,deleter},{thread});
    --Word(owner+4);
    thread=value;
}
inline U __stdcall GetHeap() { return 1; }
inline void* __stdcall Allocate(U heap,U flags,U bytes) {
    Check(heap==1 && !flags && bytes==4);
    return std::calloc(1,bytes);
}
inline U __stdcall Release(U heap,U flags,void* p) {
    Check(heap==1 && !flags);
    std::free(p);
    return 1;
}
inline void Init() {
    HookJump(0xb81330,reinterpret_cast<void*>(Tick));
    HookJump(0xefdfec,reinterpret_cast<void*>(Skip));
    HookJump(0xefbe80,reinterpret_cast<void*>(GetThread));
    HookJump(0xefcbd0,reinterpret_cast<void*>(SetThread));
    SetImport(0x10c5594,reinterpret_cast<void*>(GetHeap));
    SetImport(0x10c558c,reinterpret_cast<void*>(Allocate));
    SetImport(0x10c5590,reinterpret_cast<void*>(Release));
    Word(0x18ca78c)=floats::Bits(0.125f);
    Word(0x18ca790)=8;
    Call(0x518ff0);
    Check(Word(0x18ca4d0)==manager && Call(0x518fc0)==manager);
    U control=Word(0x1934744);
    Check(Call(0x519ce0,{0,control},{0x1532618})==control+16);
}
inline void Finish() { Call(0x109c300); Check(!thread); }
struct Scope {
    U parent,pad;
    int64_t start;
    const char* name;
    Scope(const char* label) { Check(Call(0x5190e0,{P(label),0,0,0,P(this)})==P(this)); }
    ~Scope() { Call(0x5191a0,{},{P(this)}); }
};
inline void Color(U value) { Call(0x519330,{},{value}); }
inline void Mark(const char* name) { Call(0x519270,{},{P(name)}); }
inline void Show(bool visible) {
    U node=Call(0x518ce0,{manager});
    Check(node==thread);
    Call(0x518c20,{node});
    if (visible) {
        Word(node)=Word(node+4)=manager+8;
        Word(manager+8)=Word(manager+12)=node;
    }
}
} // namespace bartest
