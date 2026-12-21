#include "scm_resource.h"
#include "../scmbuffers_fixture.h"
#include <windows.h>

namespace scmgpu {
using scm32::Word;
using scm32::Ref;
using batch32::Control;

static U table[17],*device=table,buffer[4],control[3];
struct Token { U* methods; U kind; Control ref; };
static Token slots[16]{};
static void __thiscall Dispose(Control* c) {
    auto* t=reinterpret_cast<Token*>(P(c)-offsetof(Token,ref));
    Check(c->strong==0 && c->weak==1);
    Drop(t->kind);
}
static void __thiscall Destroy(Control* c) { Check(!c->strong && !c->weak); }
static Ref* Create(Ref* out,U kind) {
    Check(kind<16 && !slots[kind].ref.weak);
    auto& t=slots[kind];
    t={buffer,kind,{P(control),1,1}};
    *out={&t,&t.ref};
    return out;
}
static U* __thiscall Context(U** p) {
    Check(p==&device);
    static U ctx[6]{};
    ctx[1]=api;
    ctx[4]=1<<8;
    return ctx;
}
static Ref* __thiscall Format(U** p,Ref* out,U type) {
    Check(p==&device && type>=12 && type<=15);
    Event(type);
    return Create(out,type);
}
static Ref* __thiscall Vertex(U** p,Ref* out,U* c) {
    Check(p==&device && c[1]==2 && c[2]==1 && !(c[5]&255));
    InitBuffer(VB,c[3],c[4]);
    return Create(out,VB);
}
static Ref* __thiscall Index(U** p,Ref* out,U* c) {
    Check(p==&device && c[1]==1 && c[3]==1 && !(c[4]&255));
    InitBuffer(IB,c[2],2);
    return Create(out,IB);
}
static void* __thiscall Map(Token* t,U offset,U size,U flags) {
    return Lock(t->kind,offset,size,flags);
}
static void __thiscall Unmap(Token* t) { Unlock(t->kind); }

struct Original {
    static void Publish(const std::string& name,bool create,bool discard) {
        scm32::Resource d;
        Check(d.Load(name));
        U p=d.mesh;
        auto* flags=reinterpret_cast<uint8_t*>(p+0x6c);
        Check(!flags[0] && flags[1]);
        flags[1]=create;
        if (discard) Call(0x5d8570,{0,0,0,0,p});
        else Call(0x5d8540,{p});
        Check(flags[0] && !Word(p+0x24) && !Word(p+0x28));
        Call(0x5d8540,{p});
        Check(bool(Word(p+0x80))==!discard && bool(Word(p+0x88))==!discard);
        Check(bool(Word(p+0x70))==(create && !discard));
        Check(bool(Word(p+0x78))==(create && !discard));
        Check(d.Find(file.data()+64)>=0);
        d.Drop();
        for (auto& t:slots) Check(!t.ref.weak);
    }
};
static void Prepare() {
    scm32::Prepare();
    table[2]=P(reinterpret_cast<void*>(Context));
    table[14]=P(reinterpret_cast<void*>(Format));
    table[15]=P(reinterpret_cast<void*>(Vertex));
    table[16]=P(reinterpret_cast<void*>(Index));
    buffer[2]=P(reinterpret_cast<void*>(Map));
    buffer[3]=P(reinterpret_cast<void*>(Unmap));
    control[1]=P(reinterpret_cast<void*>(Dispose));
    control[2]=P(reinterpret_cast<void*>(Destroy));
    Word(0x18f3238)=P(&device);
    Call(0xba90c0);
    Call(0xba92a0);
    Call(0xbb7510);
    *reinterpret_cast<uint8_t*>(0x151ffa5)=1;
    U packed[27];
    std::memset(packed,0xcc,sizeof packed);
    Call(0x5d8440,{P(packed)});
    for (U i=0;i<27;++i)
        Check(packed[i]==((i==3 || i==4 || i==16) ? 0xccccccccu : 0u));
}
} // namespace scmgpu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HMODULE dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto half=GetProcAddress(dll,"D3DXFloat32To16Array");
    if (!half) return 3;
    SetImport(0x10c5a84,reinterpret_cast<void*>(half));
    scmgpu::Prepare();
    int result=scmgpu::Run<scmgpu::Original>(argc,argv);
    FreeLibrary(dll);
    return result;
}
