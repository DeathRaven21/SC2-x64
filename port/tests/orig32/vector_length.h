#pragma once
#include "engine_stats.h"
#include <cstdlib>
#include <string>

// These probes run at the end of an isolated runner. The original CRT is
// absent. Check the exception object and free its strings at the throw site,
// returning directly from the helper with its SEH registration removed.
namespace vector32 {
using U=std::uint32_t;
static bool captured;
extern "C" __attribute__((used)) void __cdecl CaptureVectorLengthError(U object,U info) {
    if (info!=0x1443214 || *reinterpret_cast<U*>(object)!=0x130b39c) std::abort();
    for (U p:{object+12,object-28}) {
        auto* text=reinterpret_cast<stats32::Text*>(p);
        if (std::string(text->c_str(),text->size)!="vector<T> too long") std::abort();
        Call(0x4034a0,{0,p});
    }
    captured=true;
}
__attribute__((naked)) static void __stdcall CaptureThrow(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureVectorLengthError\n\t"
                     "movl %fs:0,%esp\n\tpopl %eax\n\tmovl %eax,%fs:0\n\taddl $8,%esp\n\tret");
}
// 621aa0 and 7a4f40 additionally save EBP and aligns ESP before setting up SEH.
__attribute__((naked)) static void __stdcall CaptureAlignedThrow(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureVectorLengthError\n\t"
                     "movl %fs:0,%esp\n\tpopl %eax\n\tmovl %eax,%fs:0\n\tleave\n\tret");
}

inline void CheckLengthError(U f) {
    switch (f) {
    case 0x6207f0: case 0x620a40: case 0x6210e0: case 0x621440: case 0x6217c0: case 0x621aa0:
    case 0x75af50: case 0x7a4f40: case 0x849f40: break;
    default: std::abort();
    }
    captured=false;
    HookJump(0xf0dc2a,reinterpret_cast<void*>((f==0x621aa0 || f==0x7a4f40) ? CaptureAlignedThrow : CaptureThrow));
    Call(f);
    if (!captured) std::abort();
}
} // namespace vector32
