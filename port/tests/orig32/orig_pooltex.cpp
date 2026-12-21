#include "d3dpool_probe.h"
#include "disk.h"
#include "../pooltex_fixture.h"

namespace pool {
using bvser32::Word;
using bvser32::Slot;
using watch32::Text;

struct Factory { U table,type,preload; };
struct State { Text name{""}; U pad=0,waiting=1,unused[3]{}; };
struct RequestHandle { State* state; U padding[2]; U available; };
static State states[10];
static RequestHandle requests[10];
static U next;
static Factory* factories[2];
static U count,host,disk[23],vfsTable[5],*vfs=vfsTable;
static Ref held,files[17];
static U Count(Ref r) { return r.control ? r.control->count : 0; }
static U __cdecl Device() { return P(device); }
static void __cdecl Once(U,U) {}
static void __cdecl Message(const char* format,...) {
    char s[512];
    va_list ap;
    va_start(ap,format);
    std::vsnprintf(s,sizeof(s),format,ap);
    va_end(ap);
    Log(s);
}
static Text* __thiscall Resolve(void*,Text* out,const char* key) {
    ResolvePath(key);
    *out=Text("");
    return out;
}
static void __thiscall Register(void* self,Factory* f) {
    Check(count<2 && f->table==0x1346538 && self==&host);
    factories[count++]=f;
}
static void __stdcall Unregister(Factory* f) {
    Check(count && factories[--count]==f && f->table==0x1346538);
}
static Ref* __thiscall Texture(void*,Ref* out,U* c) {
    Upload(reinterpret_cast<Text*>(c+2)->c_str(),reinterpret_cast<char*>(c[11]),
           c[12]-c[11],c[1],c[14],c[17]);
    *out={};
    return out;
}
extern "C" __attribute__((used)) U __cdecl GetData(Ref* out,const char* key,U flags,U type) {
    bool deferred=type==factories[1]->type;
    auto* f=factories[deferred];
    Check(type==f->type);
    if (!Lookup(key,flags,deferred)) { *out={}; return P(out); }
    bool keep=!deferred && std::strcmp(key,alias)==0;
    if (keep && held.ptr) { *out=Retain(held); return P(out); }
    Virtual(P(f),4,{P(out),P(key),type});
    if (keep) held=Retain(*out);
    return P(out);
}
static __attribute__((naked)) void GetView() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _GetData\n\taddl $16,%esp\n\tret");
}
extern "C" __attribute__((used)) U __cdecl ReadData(U out,const char* key) {
    return Call(0xb5abb0,{0,Read(key)?bytes:0},{out,P(blob.data())});
}
static __attribute__((naked)) void ReadView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _ReadData\n\taddl $8,%esp\n\tret");
}
extern "C" __attribute__((used)) U __cdecl RequestData(Ref* out,const char* key,U type) {
    Check(type==factories[0]->type && next<std::size(requests));
    RequestPath(key);
    states[next].name=Text(key);
    auto& request=requests[next];
    request={states+next,{0,0},ready};
    ++next;
    *out={requestFailed?nullptr:&request,nullptr};
    return P(out);
}
static __attribute__((naked)) void RequestView() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\t"
                 "call _RequestData\n\taddl $12,%esp\n\tret");
}
static void Start() {
    SetUp();
    if (real) disk32::Setup();
    else bvser32::Redirect();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Message));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    if (!real) HookJump(0x475430,reinterpret_cast<void*>(ReadView));
    HookJump(0x4d6570,reinterpret_cast<void*>(Register));
    HookJump(0x4d6640,reinterpret_cast<void*>(Unregister));
    HookJump(0x4d86c0,reinterpret_cast<void*>(GetView));
    HookJump(0x4d8710,reinterpret_cast<void*>(RequestView));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    device_test::slots[0x28/4]=Address(Texture);
    Word(0x18ca4b4)=P(&host);
    if (!real) Word(0x18ca488)=P(disk);
    disk[0x58/4]=P(&vfs);
    vfsTable[4]=Address(Resolve);
    Call(0xb5ae60);
    Call(0x441eb0);
    Call(0x441fe0);
    Call(0x442d40);
    Begin(false);
    Call(0x447530);
    Check(count==2 && P(factories[0])==Word(0x18ca478) && P(factories[1])==Word(0x18ca47c));
    for (auto* f:factories) Virtual(P(f),0);
}
static void BeginFiles() { next=0; }
static void Stage(const char* key,U i) {
    auto* f=factories[i];
    Ref pre{},out{};
    Virtual(P(f),8,{P(&pre),P(key),f->type});
    Ref arg=Retain(pre);
    Virtual(P(f),12,{P(&out),P(key),f->type,P(arg.ptr),P(arg.control),f->preload});
    if (pre.ptr) {
        U copy[4]{};
        Call(0x44b060,{P(copy),0,P(pre.ptr)});
        Trace('C',copy[3]-copy[2],copy[2]==Word(P(pre.ptr)+8),Word(copy[1]+4));
        Call(0x441c80,{P(copy)});
    }
    Trace('s',Count(pre),Count(out));
    Drop(out);
    Drop(pre);
}
static void Load(U i,U slot,const char* key,U flags=0,bool fallback=false) {
    auto& r=files[i];
    if (slot==0x3c) Pool(slot,{P(&r),P(key),P(blob.data()),bytes});
    else if (slot==0x38) Pool(slot,{P(&r),P(key)});
    else Pool(slot,{P(&r),P(key),flags,fallback});
    Trace('l',i,bool(r.ptr),Count(r));
}
static void Request(const char* key) {
    Ref r{};
    Pool(0x34,{P(&r),P(key)});
    Trace('r',bool(r.ptr));
    Drop(r);
}
static void Ready(U i) {
    for (auto& r:requests) r.available=ready;
    Trace('a',Virtual(P(files[i].ptr),16)&255);
}
static void Compare(U i,U j) { Trace('=',files[i].ptr==files[j].ptr); }
static void Dump() {
    char buf[4096];
    U stream[]{0x13a6b50,0,0,0,P(buf),P(buf),P(buf+sizeof(buf))};
    Pool(0x5c,{P(stream)});
    DumpText(buf,reinterpret_cast<char*>(stream[5]));
}
static void Notify(const char* key,U action) {
    watch32::SendEvent(reinterpret_cast<watch32::Listener*>(resources+1),key,action,45);
}
static void SetSkip(U n) { Pool(0,{n}); Trace('m',Pool(4)); }
static void DropFile(U i) { Drop(files[i]); }
static void EndFiles() {
    for (auto& file:files) Drop(file);
    Drop(held);
    Call(0x4460d0);
    Word(0x193735c)&=~1u;
    Dump();
}
static auto MountPack(const char* name) { return disk32::Mount(name); }
static void LoadPackFile(const char* name) {
    Ref file{},image{};
    Pool(0x38,{P(&file),P(name)});
    Check(file.ptr);
    Virtual(P(file.ptr),0x14,{P(&image)});
    Drop(image);
    Drop(file);
}
static void Stop() {
    U types[]={factories[1]->type,factories[0]->type,bvser32::Lookup(0x152d6b4),factories[0]->preload};
    while (count) {
        U f=P(factories[count-1]);
        Call(0x44ee00,{f});
        Call(0xbbc8a0,{},{f});
    }
    Close();
    sheets::CheckReferences();
    sheets::Stop();
    if (real) disk32::Finish();
    for (U t:types) Call(Slot(t,2),{0,t},{0});
}
} // namespace pool
#include "../pooltex_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return pool::Archives();
    return pool::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
