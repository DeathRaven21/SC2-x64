#pragma once
#include "blueprint.h"
#include <cstdarg>

namespace ability32 {
using namespace blueprint32;
inline int __cdecl FormatText(char* out,U n,const char* fmt,va_list ap) { return _vsnprintf(out,n,fmt,ap); }
inline void RegisterTypes() {
    blueprint32::Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xf21edc,reinterpret_cast<void*>(FormatText));
    for (U a=0x1068090;a<=0x10682f0;a+=0x20) Call(a);
    for (U a:{0x10699c0u,0x10699e0u,0x106b940u,0x106b960u,0x1068a30u,0x10683a0u,0x10683c0u,0x10683e0u})
        Call(a);
}
inline const char* Name(U t) { return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})); }
inline void EndTypes() {
    for (U k=16;k--;) {
        U t=0x18cfe58+k*0x68;
        Call(0x109d620+0x60*k);
        Check(Word(t)==0x131f4a4 && !Word(t+0x3c));
    }
}
} // namespace ability32
