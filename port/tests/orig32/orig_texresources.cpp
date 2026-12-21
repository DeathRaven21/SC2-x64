#include "bvser.h"
#include "engine_stats.h"
#include "batchtex.h"
#include "../texresources_fixture.h"

using namespace tex_test;
using batch32::Shared;
using batch32::Node;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
struct Buffer {
    Shared<char> data;
    char *first,*last;
};
struct Context {
    U vt,source;
    stats32::Text name;
    Buffer bytes;
    U type,usage,format,levels,skip,w,h,extra;
};
struct Texture { U* vt; Context context; };
struct SheetObj {
    U vt;
    Node ring;
    Context context;
    Shared<Texture> texture;
};
static_assert(sizeof(SheetObj)==0x68 && sizeof(Context)==0x54);
struct RequestState { stats32::Text name; U pad; U waiting=1; U unused[3]; };
struct RequestHandle { RequestState* state; U pad[2]; U available; };
static RequestState state{};
static RequestHandle request{&state,{0,0},0};
static Shared<SheetObj> loaded,finished;
static Shared<Buffer> staged;
static SheetObj direct;
static Node ring{&ring,&ring};
static U ownerSlots[15],resourceSlots[11],driverSlots[11],textureSlots[2];
static U* owner=ownerSlots;
static U* resources=resourceSlots;
static U* driver=driverSlots;
static U factory[]{0x1340548,0,0},deferred[]{0x13405b8,0,0};
static Texture objects[9];
static void Emit(const Context& c) {
    Data(c.name.c_str(),c.bytes.first,P(c.bytes.last)-P(c.bytes.first),c.source,c.type,
         c.usage,c.format,c.levels,c.skip,c.w,c.h,c.extra);
}
template<class F> static U Address(F f) { return P(reinterpret_cast<void*>(f)); }
static U __cdecl Device() { return P(&owner); }
static U __thiscall Resources(void*) { return P(&resources); }
static U __thiscall Skip(void*) { return skipLevels; }
static Shared<SheetObj>* __thiscall ResolveTexture(void*,Shared<SheetObj>* out,const char* path,
                                                  U flags,U fallback) {
    Resolve(path,flags,(fallback&255)!=0);
    ++loaded.control->strong;
    *out=loaded;
    return out;
}
static Context* __thiscall GetContext(Texture* tex) { return &tex->context; }
static Shared<Texture>* __thiscall CreateTexture(void*,Shared<Texture>* out,const Context* c) {
    Driver();
    Emit(*c);
    *out={};
    if (!driverFailure) {
        Check(serial<9);
        auto& t=objects[serial];
        t.vt=textureSlots;
        t.context=*c;
        t.context.w=width;
        t.context.h=height;
        t.context.extra=option;
        out->ptr=&t;
    }
    return out;
}
extern "C" __attribute__((used)) U __cdecl ReadData(U out,const char* path) {
    Loading(path);
    return Call(0xb5abb0,{0,missing?0:U(file.size())},{out,P(file.data())});
}
static __attribute__((naked)) void ReadFileView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _ReadData\n\taddl $8,%esp\n\tret");
}
extern "C" __attribute__((used)) U __cdecl RequestData(Shared<RequestHandle>* out,const char* path,U type) {
    Check(type==factory[1]);
    Request(path);
    state.name.size=U(std::strlen(path));
    state.name.capacity=16;
    state.name.heap=const_cast<char*>(path);
    request.available=0;
    *out={missingRequest?nullptr:&request,nullptr};
    return P(out);
}
static __attribute__((naked)) void RequestView() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\t"
                 "call _RequestData\n\taddl $12,%esp\n\tret");
}
static const char* TypeName(U type) {
    return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type}));
}
static void Setup() {
    bvser32::Redirect();
    HookJump(0x475430,reinterpret_cast<void*>(ReadFileView));
    HookJump(0x4d8710,reinterpret_cast<void*>(RequestView));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    Word(0x18f3238)=P(&driver);
    ownerSlots[14]=Address(Resources);
    resourceSlots[1]=Address(Skip);
    resourceSlots[10]=Address(ResolveTexture);
    driverSlots[10]=Address(CreateTexture);
    textureSlots[1]=Address(GetContext);
    Call(0xb5ae60);
    Call(0x441eb0);
    Call(0x441fe0);
    Call(0x442d40);
    Call(0x448080,{0,P(factory)});
    Call(0x4483d0,{0,P(deferred)});
    U sheet=Lookup(0x152d6b4);
    Check(Word(sheet+8)==4 && Word(factory[1]+8)==sizeof(SheetObj) && Word(deferred[1]+8)==0x1c);
    for (auto* f:{factory,deferred}) {
        Check(f[2] && f[2]==Lookup(0x152d730));
        U base=Word(f[1]+0x2c);
        Check(Word(f[1]+0x30)-base==20 && Word(base+4)==sheet);
        std::printf("%s/%s/%s\n",TypeName(f[1]),TypeName(sheet),TypeName(f[2]));
    }
}
static void Teardown() {
    for (auto t:{deferred[1],factory[1],Lookup(0x152d6b4),factory[2]})
        Call(Slot(t,2),{0,t},{0});
}
static void Invalid(const char* path) {
    Shared<void> bad{};
    for (U address:{0x4428a0u,0x442a40u}) {
        Call(address,{0,P(factory)},{P(&bad),P(path)});
        Check(!bad.ptr && !bad.control);
    }
}
static U Invoke(U obj,U slot,std::initializer_list<U> args={}) {
    return Call(Slot(obj,slot),{0,obj},args);
}
static void Construct(const char* path) {
    Call(0x4428a0,{0,P(factory)},{P(&loaded),P(path)});
    Call(0x442a40,{0,P(factory)},{P(&staged),P(path)});
    ++staged.control->strong;
    Call(0x442b30,{0,P(factory)},{P(&finished),P(path),P(staged.ptr),P(staged.control)});
    Call(0x4421a0,{},{P(&direct),P(path),P(file.data()),U(file.size())});
    Check(loaded.ptr && finished.ptr && staged.ptr && direct.context.bytes.first!=file.data());
    Check(staged.ptr->data.control->strong==2 && finished.ptr->context.bytes.first==staged.ptr->first);
    for (auto* o:{loaded.ptr,finished.ptr,&direct}) {
        Check(o->ring.next==&o->ring && (Invoke(P(o),4)&255));
        Emit(o->context);
    }
    ring.prev=ring.next=&loaded.ptr->ring;
    loaded.ptr->ring={&ring,&ring};
    Buffer view{};
    for (unsigned j=0;j<2;++j) {
        Check(Call(0x442380,{0,0,0,0,P(&view)},{P(staged.ptr)})==P(&view));
        Check(view.first==staged.ptr->first && view.last==staged.ptr->last);
        Check(view.data.control->strong==3);
    }
    Call(0x441c80,{P(&view)});
    Shared<SheetObj> alias=loaded;
    ++alias.control->strong;
    Call(0x442f00,{P(&alias)});
    Check(loaded.control->strong==1 && staged.ptr->data.control->strong==2);
}
static void Reject(U s) {
    U p=77,a=P(&p);
    Check(!(Invoke(s,6,{P(&p),P(&a)})&255));
    Check(!(Invoke(s,7,{0,P(&p),P(&a)})&255));
    Check(!(Invoke(s,8)&255) && !(Invoke(s,9,{0})&255) && !(Invoke(s,10,{0,1})&255));
    Check(a==P(&p) && p==77);
}
static void Query(U s) {
    float size[3]{};
    U dims[2]{};
    Shared<Texture> tex{};
    Invoke(s,1,{P(size)});
    Invoke(s,2,{P(dims)});
    auto opt=Invoke(s,3);
    Invoke(s,5,{P(&tex)});
    Sheet(size[0],size[1],size[2],dims[0],dims[1],opt,bool(tex.ptr));
}
static void Deferred(const char* path) {
    Shared<void> no{},d{},empty{};
    missingRequest=true;
    Call(0x443380,{0,P(deferred)},{P(&no),P(path)});
    Check(no.ptr && !(Invoke(P(no.ptr),4)&255));
    missingRequest=false;
    Call(0x443380,{0,P(deferred)},{P(&d),P(path)});
    auto s=P(d.ptr);
    Check(!(Invoke(s,4)&255) && Call(0x4431b0,{s})==0);
    Reject(s);
    Query(s);
    request.available=1;
    Check(Call(0x4431b0,{s})==file.size() && loaded.control->strong==2);
    Query(s);
    Check((Invoke(s,4)&255) && Call(0x4431b0,{s})==0);
    Reject(s);
    Call(0x4434d0,{0,P(deferred)},{P(&empty),P(path)});
    Check(!empty.ptr && !empty.control);
    ++staged.control->strong;
    Call(0x4434f0,{0,P(deferred)},{P(&empty),P(path),P(staged.ptr),P(staged.control)});
    Check(!empty.ptr && !empty.control);
    Call(0x4435b0,{P(&d)});
    Call(0x443570,{P(&no)});
    Check(loaded.control->strong==1 && staged.control->strong==1);
}
static void Operate(unsigned i) {
    Emit(loaded.ptr->context);
    missing=true;
    Call(0x442620,{0,P(loaded.ptr)});
    Query(P(loaded.ptr));
    missing=false;
    file.front()^=17;
    Call(0x442620,{0,P(loaded.ptr)});
    Query(P(loaded.ptr));
    Reject(P(finished.ptr));
    Check(Call(0x442530,{0,0,0,0,0,P(finished.ptr)})&255);
    Query(P(finished.ptr));
    driverFailure=true;
    Shared<Texture> empty{};
    Check(!(Call(0x442530,{0,0,0,0,0,P(&direct)})&255));
    Invoke(P(&direct),5,{P(&empty)});
    Check(!empty.ptr && !direct.context.bytes.first);
    driverFailure=false;
    auto& b=*staged.ptr;
    ++b.data.control->strong;
    Call(0x442470,{0,P(&direct)},{P(b.data.ptr),P(b.data.control),P(b.first),P(b.last)});
    if (i%2) Reject(P(&direct));
    Query(P(&direct));
    driverFailure=true;
    Call(0x442620,{0,P(loaded.ptr)});
    Invoke(P(loaded.ptr),5,{P(&empty)});
    Check(!empty.ptr);
    Emit(loaded.ptr->context);
    driverFailure=false;
}
static void Destruct() {
    Call(0x442ca0,{P(&loaded)});
    Invoke(P(&direct),0,{0});
    Call(0x4435f0,{P(&finished)});
    Check(staged.ptr->data.control->strong==1 && ring.next==&ring);
    Call(0x442d00,{P(&staged)});
}
#include "../texresources_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Exercise(argc>1?std::atoi(argv[1]):512);
}
