#pragma once
#include "maui_font.h"
#include "batchtex.h"
#include "../mauieditdraw_fixture.h"
#include <cstdarg>

namespace mauitest {
using namespace maui32;
inline bool dump;
static void __cdecl Log(const char* fmt,...) {
    if (!dump) return;
    std::va_list args;
    va_start(args,fmt);
    std::vprintf(fmt,args);
    std::putchar('\n');
    va_end(args);
}

static U solidType;
static void __stdcall Texture(const batch32::Shared<batch32::Raw>* ref) {
    const auto& t=*ref->ptr;
    if (t.table==solidType) geometry.Solid(Word(P(&t)+0x20));
    else {
        auto& d=*t.data.ptr;
        geometry.Glyph(t.width,t.height,d.first,U(d.last-d.first));
    }
}
static void __stdcall Quad(void* a,void* b,void* c,void* d) { geometry.Quad(a,b,c,d); }

inline void PrepareText() {
    Prepare(true);
    PrepareFont();
    Call(0x1086eb0);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156a06c);
    Check(type==0x18ec540 && Word(type+8)==0x1a8);
    Check(Call(0x9ad620)==type && Call(0x9ad640)==type && Call(0x9aee80)==type);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x9ad740)),"CMauiText"));
    U local[20]{};
    Check(Call(0x9ad750,{0,P(local)},{0})==P(local) && local[0]==0x131f4a4);
    Call(0x1065f10);
    Call(0x1086530);
    Call(0x1086ed0);
    Call(0x1086ef0);
    for (U f=0x1086f10;f<=0x1086fa0;f+=16) Call(f);
    Call(0x1086fb0);
    Check(Word(0x18ec5a4)==0x7fc00000);
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0x1063ec0);
    Call(0x1063f00);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Texture));
    HookJump(0x43aff0,reinterpret_cast<void*>(Quad));
}
inline void FinishText() {
    Call(0x1099ce0);
    Call(0x1099ca0);
    Call(0x1099c60);
    Check(Call(0x9995a0)==0x1577e44);
    Call(0x109b920);
    Call(0x10b9ad0);
    FinishFont();
    Finish();
}
// As in mauictrllua, supply dynamic reflection for the abstract parent.
static U __thiscall Class(void*) { return 0x18ea5f8; }
static U __thiscall Ref(void* self,U* out) {
    out[0]=P(self);out[1]=Class(self);
    return P(out);
}
struct TextRoot : State {
    U root[0x140/4]{},storage[29]{},child=0;
    TextRoot() { Bind(); }
    void Build() {
        U p=P(root);
        Construct(p,"root");
        Root(p);
        std::memcpy(storage,reinterpret_cast<void*>(Word(p)-4),sizeof storage);
        storage[1]=P(reinterpret_cast<void*>(Class));
        storage[2]=P(reinterpret_cast<void*>(Ref));
        root[0]=P(storage+1);
    }
    void RenderText(Style style,U type,U vtable,U address) {
        child=Call(0x983d70,{0,P(root),P(root)});
        Check(child && Word(child)==vtable);
        U ref[2]{},renderer[2]{};
        Check(Call(Slot(child,1),{0,child},{P(ref)})==P(ref));
        Check(ref[0]==child && ref[1]==type);
        Word(child+0xf0)=Bits(style.Alpha());Word(child+0xf4)=Bits(style.Fade());
        Word(child+0xf8)=style.Color(0);
        geometry.Word(Word(child+0x150));
        geometry.Word(Word(child+0x154));
        Call(address,{0,child},{P(renderer),style.i});
    }
    void End() {
        Call(0x983dc0,{0,P(root)});
        Check(Byte(child+0xec));
        Delete(child,true);
        Delete(P(root));
    }
};
} // namespace mauitest
