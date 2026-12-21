#include "prim_programs.h"
#include "../prim_render_fixture.h"
#include <windows.h>

namespace p=program32;
using render_test::Expect;
using Vertex=prim32::Vertex;
using Matrix=prim32::Matrix;
using batch32::Shared;
using batch32::Control;
using p::Address;

struct Native { U* slots; U id; };
struct Surface { U* slots; Backing storage; Native native; };
struct Counter : Control { Surface* surface; };
using Ref=Shared<Surface>;
static U surfaceSlots[9],textureSlots[7],targetSlots[3],rendererSlots[57],atlas[0x4c/4];
static U* renderer=rendererSlots;
static Ref manual[4]{};
static Native targets[]{{targetSlots,1},{targetSlots,2}};
static Shared<batch32::Raw> raw[10]{};

static void __thiscall Dispose(Counter* c) { delete c->surface; }
static void __thiscall Destroy(Counter* c) { delete c; }
static bool __thiscall Lock(Surface* s,U* pitch,void** pixels) { return s->storage.Lock(*pitch,*pixels); }
static bool __thiscall Unlock(Surface* s) { s->storage.Unlock(); return true; }
static Shared<Native>* __thiscall GetTexture(Surface* s,Shared<Native>* out) {
    *out={&s->native,nullptr};
    return out;
}
static Ref* __thiscall CreateSurface(void*,Ref* out,U w,U h,U format) {
    static U counts[]{0,Address(Dispose),Address(Destroy)};
    out->ptr=new Surface{surfaceSlots,Backing(w,h,format,false),{textureSlots,0}};
    out->ptr->native.id=out->ptr->storage.id;
    out->control=new Counter{{P(counts),1,1},out->ptr};
    return out;
}
static void __thiscall BindTexture(Native* t,U stage) { render_test::BindTexture(t->id,stage); }
static void __thiscall BindTarget(Native* t,U stage) { render_test::BindTarget(t->id,stage); }
static void __thiscall ClearAll(void*) { render_test::ClearTextures(); }
static void __thiscall ClearOne(void*,U stage) { render_test::ClearTexture(stage); }
static U __thiscall Renderer(void*) { return P(&renderer); }
static void __thiscall Draw(void*,U* c) {
    Expect(c[0]==0x13a6cc4);
    render_test::Draw(c[1],c[2],c[3],c[4],c[5],int(c[6]));
}
static p::Sheet* __thiscall Stream(p::Sheet* s,U index) { Expect(!index); return s; }
static void* __thiscall Map(p::Sheet* s,U first,U count,U append,U discard) {
    return render_test::Map(s->id,first,count,(append&255)!=0,(discard&255)!=0);
}
static void __thiscall Unmap(p::Sheet* s) { render_test::Unmap(s->id); }
static void __thiscall Bind(p::Sheet* s) { render_test::Geometry(s->id,true); }
static void __thiscall Unbind(p::Sheet* s) { render_test::Geometry(s->id,false); }
static void __stdcall ViewProjection(const Matrix* matrix) { floats::Print(*matrix); }
static void __stdcall Apply(U library,int program) {
    Expect(library==P(&p::shader));
    render_test::SetShader(program);
}
static void __stdcall Sampler(U stage,const U* sampler) { render_test::SetSampler(stage,*sampler); }

static void Setup() {
    p::Prepare();
    U empty[]{1,1};
    Expect(Call(0x43ce60,{0,P(empty)})==P(empty) && !empty[0] && !empty[1]);
    p::ownerSlots[1]=Address(Renderer);
    rendererSlots[43]=Address(ClearAll);
    rendererSlots[44]=Address(ClearOne);
    rendererSlots[56]=Address(Draw);
    *reinterpret_cast<U*>(0x18f3238)=P(&renderer);
    p::resourceSlots[17]=Address(CreateSurface);
    p::sheetSlots[2]=p::indexSlots[7]=Address(Map);
    p::sheetSlots[3]=p::indexSlots[8]=Address(Unmap);
    p::sheetSlots[8]=Address(Stream);
    p::sheetSlots[9]=p::indexSlots[9]=Address(Bind);
    p::sheetSlots[10]=p::indexSlots[10]=Address(Unbind);
    surfaceSlots[5]=Address(GetTexture);
    surfaceSlots[6]=Address(Lock);
    surfaceSlots[8]=Address(Unlock);
    textureSlots[6]=Address(BindTexture);
    targetSlots[2]=Address(BindTarget);
    HookJump(0x45fa00,reinterpret_cast<void*>(ViewProjection));
    HookJump(0x4612a0,reinterpret_cast<void*>(Apply));
    HookJump(0x4613e0,reinterpret_cast<void*>(Sampler));
    Call(0x44e410,{},{P(atlas)});
    p::Create(atlas);
    for (unsigned i=0;i<3;++i) CreateSurface(nullptr,&manual[i],8,8,0);
    for (unsigned i=0;i<10;++i) {
        auto [w,h,pad]=render_test::textures[i];
        auto blocks=Blocks(w,h,0x44dc10+i);
        Call(0x44dc10,{0,w},{P(&raw[i]),h,P(blocks.data())});
        auto& t=*raw[i].ptr;
        t.width-=2*pad;
        t.height-=2*pad;
        t.border=pad;
    }
}
static void Teardown() {
    p::Destroy();
    Call(0x44e620,{},{P(atlas)});
    U event[]{1,1};
    Call(0x434670,{0,0,0,0,P(&p::owner.listeners),P(event)});
    Expect(p::owner.listeners.next==&p::owner.listeners);
    for (auto& t:raw) {
        Expect(t.control->strong==1);
        Call(0x44e880,{P(&t)});
    }
    for (auto& r:manual) Call(0x427180,{0,P(&r)});
    Expect(!live && !render_test::locked);
}
static void SelectName(const char* name) { p::Select(name); }
static void Override(const char* name,bool yuv) {
    p::Text text{};
    text.heap=const_cast<char*>(name);
    text.size=std::strlen(name);
    text.capacity=16;
    Call(0x43af40,{0,0,0,0,P(&p::batch)},{P(&text),U(yuv)});
}
static void SetSlot(U index,U id,bool indexed) {
    auto s=manual[id];
    if (s.control) ++s.control->strong;
    if (indexed) Call(0x43abf0,{0,index,P(&p::batch)},{P(s.ptr),P(s.control)});
    else Call(0x43ad00,{},{P(&p::batch),P(s.ptr),P(s.control)});
}
static void SetTarget(U id) {
    Shared<Native> ref{id<2 ? targets+id : nullptr,nullptr};
    Call(0x43adb0,{P(&ref),0,0,0,P(&p::batch)});
}
static void ReleaseTextures() { Call(0x43ae80,{},{P(&p::batch)}); }
static void RawTexture(U id) { Call(0x43a9d0,{0,0,0,0,0,P(&p::batch)},{P(&raw[id])}); }
static void Flush() { Call(0x43c680,{},{P(&p::batch)}); }
static void Status() {
    auto& g=p::batch.geometry;
    render_test::Summary(p::batch.current.c_str(),p::batch.program,g.vertices.size(),g.indices.size());
}
static void Issue(unsigned mode,const Vertex* v) {
    auto b=P(&p::batch);
    switch (mode) {
    case 0: Call(0x43aff0,{b},{P(v),P(v+1),P(v+2),P(v+3)}); break;
    case 1: Call(0x43b570,{b},{P(v),P(v+1),P(v+2)}); break;
    case 2: Call(0x43b8c0,{b},{P(v),P(v+1)}); break;
    case 3: Call(0x43bb60,{P(v),b}); break;
    }
}
static void SetMatrices(U mode,const Matrix& a,const Matrix& b) {
    struct Camera { U pad[7]; Matrix projection,view; } camera{{},b,a};
    if (mode==0) Call(0x43a8d0,{},{P(&p::batch),P(&a)});
    if (mode==1) Call(0x43a920,{},{P(&p::batch),P(&b)});
    if (mode==2) Call(0x43a970,{},{P(&p::batch),P(&camera)});
}

static void Multiply(const Matrix& a,const Matrix& b) {
    Matrix result{};
    Expect(Call(0xfb9eca,{},{P(&result),P(&a),P(&b)})==P(&result));
    floats::Print(result);
}

#include "../primrender_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll ? GetProcAddress(dll,"D3DXMatrixMultiply") : nullptr;
    if (!multiply) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    auto result=Exercise(argc>1?std::atoi(argv[1]):1024);
    FreeLibrary(dll);
    return result;
}
