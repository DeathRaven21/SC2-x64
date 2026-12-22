#pragma once
#include "range_renderer.h"
#include "../renviewport_fixture.h"

namespace renview {
using bvser32::Word;
inline U& Field(U p,U offset) { return Word(p+offset); }
static unsigned char& Flag(U p,U offset) { return *reinterpret_cast<unsigned char*>(p+offset); }
template<class Fn> static U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
template<class Fn> static void Hook(U address,Fn f) { HookJump(address,reinterpret_cast<void*>(f)); }
struct Owner { U table,strong,weak,tag; };
static void __thiscall Dispose(Owner* p) { Check(!p->strong && p->weak==1);Released(p->tag); }
static void __thiscall DestroyControl(Owner* p) { Check(!p->strong && !p->weak);p->table=0; }
static U control[]{0,Address(Dispose),Address(DestroyControl)};

static void __thiscall WideText(const wchar_t** self,const wchar_t* name,U offset,int len) {
    static struct { int refs; U unused[2]; wchar_t text[128]; } buffer{-1,{},{}};
    Check(!offset && len==-101 && std::wcslen(name)<128);
    std::wcscpy(buffer.text,name);
    *self=buffer.text;
}
static void __thiscall CreateWindowHost(U,void* parent,int id,int* pos,Size* size,int style,const wchar_t** name) {
    Created(bool(parent),id,pos[0],pos[1],size->width,size->height,style,*name);
}
static void __thiscall DeleteWindowHost(U) { std::printf(" D"); }
static void __stdcall ReleaseAtlas(U p) { Check(Word(p)==1);Released(1); }
static void __stdcall ReleaseBatch(U p) { Check(Word(p)==2);Released(2); }
static void Prepare() {
    range32::Prepare();
    Hook(0xcbef10,WideText);
    Hook(0x42f8e0,CreateWindowHost);
    Hook(0xcd4930,DeleteWindowHost);
    Hook(0x44e620,ReleaseAtlas);
    Hook(0x43a3d0,ReleaseBatch);
}
inline U Allocate(U tag) {
    U p=Call(0xefe00e,{},{8});
    Word(p)=tag;
    return p;
}
} // namespace renview
