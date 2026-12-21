#pragma once
#include "bvser.h"
#include "../barlabels_fixture.h"

namespace barlabels {
using bvser32::Word;
using floats::Bits;

static U face[16],dummy;
extern "C" U* __cdecl GetFace(int size,U* out,const char* name) {
    face[1]=2;
    face[5]=Bits(Font(size,name));
    *out=P(face);
    return out;
}
extern "C" U __cdecl TextWidth(const char* name) { return Bits(Measure(name)); }
extern "C" void __cdecl DrawLabel(float* p,U font,const char* text,U batch,U color) {
    if (!batch || font!=P(face)) std::abort();
    Draw(p[0],p[1],text,color);
}
__attribute__((naked)) static void Get() {
    __asm__ volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; call _GetFace; addl $12,%esp; ret");
}
__attribute__((naked)) static void Width() {
    __asm__ volatile("pushl 4(%esp); call _TextWidth; addl $4,%esp; movd %eax,%xmm0; ret $4");
}
__attribute__((naked)) static void Label() {
    __asm__ volatile("pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl 16(%esp);"
                     "pushl %eax; call _DrawLabel; addl $20,%esp; ret $16");
}
static void String(U addr,const char* name) {
    std::size_t n=std::strlen(name);
    if (n>15) std::abort();
    std::memcpy(reinterpret_cast<void*>(addr+4),name,n+1);
    Word(addr+20)=U(n);
    Word(addr+24)=15;
}
static void Install() {
    Word(0x18cebbc)=0x7fc00000;
    HookJump(0x429430,reinterpret_cast<void*>(Get));
    HookJump(0x42a660,reinterpret_cast<void*>(Width));
    HookJump(0x42a5c0,reinterpret_cast<void*>(Label));
}
} // namespace barlabels
