#include "diskwatch_probe.h"
#include "bvser.h"
#include "../disknotify_fixture.h"

using namespace notify_test;
using watch32::Listener;
using watch32::Event;
using watch32::Events;
using bvser32::Word;

static Listener listeners[4];
static U Current() { return Word(0x18ca490); }
static void Attach(U id);
static void Detach(U id) { Call(0x47e3c0,{},{P(listeners+id)}); }

static void __thiscall Receive(Listener* self,const Event* event) {
    auto id=U(self-listeners);
    Notify(id,event->path.c_str(),event->action,event->value);
    if (mutate && !id) {
        mutate=false;
        Detach(1);
        Attach(3);
    }
    if (id==2) Call(0x47e570,{0,P(self)},{P(event)});
}
static void Attach(U id) {
    static U vf[]{0x47e540,0x47e480,P(reinterpret_cast<void*>(Receive))};
    auto* l=listeners+id;
    Call(0x47e2a0,{},{P(l),P(id==2?"*.dds;*.hlsl":"*")});
    Require(l->owner==Current());
    l->vf=P(vf);
}
static void Clear(Events& events) {
    Call(0x482300,{P(events.first),0,0,0,0,P(events.last)});
    std::free(events.first);
}
static void Drain() {
    Events list{},copy{};
    Call(0x47e580,{0,0,0,0,0,P(listeners+2)},{P(&list)});
    Call(0x47fc10,{},{P(&copy),P(&list)});
    Clear(list);
    for (auto* e=copy.first;e!=copy.last;++e) Notify(4,e->path.c_str(),e->action,e->value);
    Call(0x47fcc0,{0,0,0,0,P(&copy)});
}

static BOOL WINAPI Counter(LARGE_INTEGER* out) { out->QuadPart=Ticks(); return TRUE; }
static BOOL WINAPI Frequency(LARGE_INTEGER* out) { out->QuadPart=1024; return TRUE; }
static HANDLE WINAPI Process() { return &tokenHandle; }
static BOOL WINAPI Token(HANDLE,DWORD,HANDLE* output) { *output=&tokenHandle; return TRUE; }
static BOOL WINAPI Lookup(LPCSTR,LPCSTR name,LUID* out) {
    out->LowPart=Policy(name);
    out->HighPart=0;
    return TRUE;
}
static BOOL WINAPI Apply(HANDLE token,BOOL,TOKEN_PRIVILEGES* data,DWORD,TOKEN_PRIVILEGES*,DWORD*) {
    Require(token==&tokenHandle && data->PrivilegeCount==1);
    last=data->Privileges[0].Luid.LowPart?0:ERROR_NOT_ALL_ASSIGNED;
    return TRUE;
}
static BOOL WINAPI CancelOne(HANDLE h) { return Cancel(h,static_cast<Directory*>(h)->read); }
static void __cdecl LogWatch(const char* format,const char* path) {
    Require(!std::strcmp(format,"Watching directory \"%s\""));
    Log(path);
}
static void __cdecl Once() {}
static void __stdcall Evict(const char* path) { Invalidate(path); }
static U __cdecl ErrorText(U out) { return Call(0x4058a0,{0,out},{P("")}); }
static void Redirect() {
    bvser32::Redirect();
    watch32::Install();
    Require(watch32::Empty());
    Word(0x18ca490)=0;
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x473c60,reinterpret_cast<void*>(Evict));
    HookJump(0x523a70,reinterpret_cast<void*>(ErrorText));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(LogWatch));
    SetImport(0x10c559c,reinterpret_cast<void*>(Process));
    SetImport(0x10c5050,reinterpret_cast<void*>(Token));
    SetImport(0x10c5004,reinterpret_cast<void*>(Lookup));
    SetImport(0x10c5008,reinterpret_cast<void*>(Apply));
    SetImport(0x10c5538,reinterpret_cast<void*>(Open));
    SetImport(0x10c5558,reinterpret_cast<void*>(Probe));
    SetImport(0x10c5528,reinterpret_cast<void*>(Start));
    SetImport(0x10c5530,reinterpret_cast<void*>(Result));
    SetImport(0x10c552c,reinterpret_cast<void*>(Last));
    SetImport(0x10c5534,reinterpret_cast<void*>(CancelOne));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
}
static void Setup() {
    Call(0x47f950);
    Require(Current()!=0);
    for (U i=0;i<3;++i) Attach(i);
}
static void Finish() {
    Drain();
    for (U i:{0,2,3}) Detach(i);
    Require(Word(Current())==Current());
    Call(0x47fad0);
    Require(!Current());
}
static bool Permissions() { return (Call(0x47f6d0)&255)!=0; }
static bool Add(const char* path) { return (Call(0x47f230,{},{Current(),P(path)})&255)!=0; }
static bool Remove(const char* path) { return (Call(0x47f540,{},{Current(),P(path)})&255)!=0; }
static void Poll() { Call(0x47f0b0,{0,0,0,0,Current()}); }
static double Elapsed(int64_t start) { return CallF(0x482800,{0,0,0,0,P(&start)}); }
#include "../disknotify_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Redirect();
    return Exercise(argc>1?std::atoi(argv[1]):128);
}
