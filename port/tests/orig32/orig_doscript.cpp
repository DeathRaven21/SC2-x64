#define CINTERFACE
#include "vfs.h"
#include "script_state.h"
#include <d3d9.h>
#include <cstdio>

namespace do_script {
using namespace disk32;
static script32::State* state;
static vfs32::Vfs* mounts32;

static void __cdecl LogLine(const char* fmt,...) {
    if (std::strcmp(fmt,"Hooked %s with %s")) return;
    va_list args;
    va_start(args,fmt);
    auto path=va_arg(args,const char*);
    auto overlay=va_arg(args,const char*);
    va_end(args);
    std::printf("L[Hooked %s with %s]",path,overlay);
}

static int __cdecl Format(char* out,size_t n,size_t limit,const char* format,va_list args) {
    return _vsnprintf_s(out,n,limit,format,args);
}
static void Begin() {
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    HookJump(0xf0e45a,reinterpret_cast<void*>(Format));
    state=new script32::State;
    for (U addr:{0x503150u,0x503350u}) {
        U prior=Word(0x1528288);
        U binding=Call(addr);
        if (Word(0x1528288)!=binding || Word(binding+16)!=prior || Word(binding+24)) std::abort();
        std::printf("%s\n%s\n",reinterpret_cast<const char*>(Word(binding+4)),
                    reinterpret_cast<const char*>(Word(binding+12)));
        Call(Slot(binding,0),{0,binding},{P(state->wrapper)});
    }
    mounts32=new vfs32::Vfs({},".");
    Call(0x502170,{},{P("/hook")});
    HookJump(0xb7d2b0,reinterpret_cast<void*>(LogLine));
}
static void Mount(const char* local,const char* prefix,bool directory) {
    mounts32->Add(local,prefix,directory);
}
static void Eval(const char* script) {
    if (state->Run(script)) {
        auto text=reinterpret_cast<const char*>(Call(0x41b060,{},{state->Get(),U(-1)}));
        std::fprintf(stderr,"script error: %s\n",text ? text : "unknown");
        std::abort();
    }
    if (state->Top()) std::abort();
}
static std::string Result() {
    U L=state->Get();
    Call(0x46f8c0,{},{L,P("result")});
    std::string result(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,1});
    return result;
}
static bool Execute(const char* path,bool local) {
    U L=state->Get(),env[5]{};
    Call(0x46f8c0,{},{L,P("box")});
    Call(0x46f450,{0,P(env)},{P(state->wrapper),U(-1)});
    U ok=Call(0x503090,{0,P(state->wrapper)},{P(path),local ? P(env) : 0})&255;
    if (state->Top()!=1 || Word(Word(L+0x20)-8)!=5) std::abort();
    Call(0x426690,{},{L,1});
    Call(0x41f710,{0,P(env)});
    return ok!=0;
}

// Exercise the unmodified shader preset loader including its call at
// 0x4642b0. Only GetDeviceCaps is supplied by the fake graphics device.
static U slots[2],cd[]{P(slots)},renderer[40];
static U __cdecl GetDevice() { return P(cd); }
static U __thiscall GetRenderer(U) { return P(renderer); }
static HRESULT WINAPI GetCaps(IDirect3DDevice9*,D3DCAPS9* caps) { *caps={}; return S_OK; }
static void Shader(const char* path) {
    IDirect3DDevice9Vtbl api{};
    api.GetDeviceCaps=GetCaps;
    IDirect3DDevice9 device{&api};
    slots[1]=P(reinterpret_cast<void*>(&GetRenderer));
    renderer[0x9c/4]=P(&device);
    HookJump(0x4332a0,reinterpret_cast<void*>(&GetDevice));
    struct Value { U state,value,backup; };
    struct Node {
        Node *left,*parent,*right;
        Text key;
        stats32::Vector<Value>* values;
        unsigned char color,nil;
    };
    struct Tree { U proxy; Node* head; U size; };
    struct Library { U pad[32]; Tree samplers,render; } library{};
    static_assert(offsetof(Node,nil)==0x2d && offsetof(Library,render)==0x8c);
    for (auto* tree:{&library.samplers,&library.render}) Call(0x466ea0,{0,0,0,0,P(tree)});
    Text filename{};
    stats32::Init(filename,path);
    Call(0x4641f0,{0,P(&filename)},{P(&library)});
    stats32::Take(filename);
    for (auto* tree:{&library.samplers,&library.render}) {
        if (tree->size!=1) std::abort();
        auto node=tree->head->parent;
        std::printf("[%s]",node->key.c_str());
        for (auto* p=node->values->begin;p!=node->values->end;++p)
            std::printf(" %u:%x:%x",p->state,p->value,tree==&library.samplers ? p->backup : 0);
        stats32::Take(node->key);
        std::free(node->values->begin);
        std::free(node->values);
        std::free(node);
        std::free(tree->head);
    }
}
static void End() {
    delete state;
    delete mounts32;
    Call(0x40f410,{0,0,0,0,0x18ce190});
}
} // namespace do_script
#include "../doscript_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    int result=do_script::Run(argc>1 ? std::atoi(argv[1]) : 220);
    disk32::Finish();
    return result;
}
