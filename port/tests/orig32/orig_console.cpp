#include "console.h"
#include "classic_locale.h"

using namespace console32;
using luastack32::Stack;
static Command cmds[24],capture,alias;
static U executeLua,saveLua;
static void __cdecl Capture(const Args* args) {
    std::printf("call");
    for (auto* p=args->begin;p!=args->end;++p) std::printf("[%s]",p->c_str());
    std::putchar(' ');
}
static void Output(U,const char* text) { std::printf("out[%s] ",text); }
static void __cdecl Log(const char* text,...) { std::printf("log[%s] ",text); }
static void Setup() {
    for (U init:{0x1063570u,0x10635b0u,0x10635f0u,0x1063630u}) Call(init);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    MakeCommand(capture,"Cap","Capture",P(reinterpret_cast<void*>(Capture)));
    MakeAlias(alias,"copy","Copy args","Cap alias");
    for (U entry:{0x420d30u,0x4210b0u}) {
        U* d=reinterpret_cast<U*>(Call(entry));
        if (*reinterpret_cast<U*>(0x1528298)!=P(d)) std::abort();
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(d[1]),
                    reinterpret_cast<const char*>(d[2]),reinterpret_cast<const char*>(d[3]));
        if (entry==0x420d30) executeLua=d[5];
        else saveLua=d[5];
    }
    // Independently check the compiler-generated release helpers.
    for (U f:{0x420c40u,0x420c70u,0x420cd0u,0x422420u}) {
        Text t{};
        stats32::Init(t,"string that does not fit the short buffer");
        Call(f,{0,0,0,0,P(&t)-(f==0x420c40?4:0)});
        if (t.size || t.capacity!=15 || t.small[0]) std::abort();
    }
    Call(0x4240c0);
    Call(0x4240f0,{P(std::malloc(48))});
}
static void Add(unsigned i,const char* name,const char* help) {
    MakeCommand(cmds[i],name,help,P(reinterpret_cast<void*>(Capture)));
}
static void Remove(unsigned i) { Destroy(cmds[i]); }
static void Find(const char* name) {
    if (auto* c=FindCommand(name)) std::printf("found[%s/%s] ",c->name,c->help);
    else std::printf("miss ");
}
static void Listing(bool verbose) {
    TempText result("prefix:");
    Call(0x420790,{0,0,0,0,0,P(&result)},{U(verbose)});
    std::printf("{%s}",result.c_str());
}
static void Complete(const char* prefix) {
    TempArgs args;
    Call(0x420910,{},{P(&args),P(prefix)});
    std::putchar('(');
    for (auto* p=args.begin;p!=args.end;++p) std::printf("[%s]",p->c_str());
    std::putchar(')');
}
static void Execute(const char* text,unsigned mode) {
    if (!mode) ExecuteCommand(text);
    else if (mode==1) Call(0x421130,{},{P(text)});
    else if (mode==4) Call(0x421000,{},{P("%s; Cap %d"),P(text),45});
    else {
        Stack s;
        s.Push(s.String(text));
        if (mode==5) {
            if (Call(0x421110,{P(s.wrapper)})) std::abort();
        } else if (mode==2 && *text) {
            if (Call(0x420d90,{P(s.wrapper)})) std::abort();
        } else if (s.Invoke(mode==2?executeLua:saveLua)) std::abort();
    }
}
static void Repeat() { Call(0x421250); }
static void History() {
    auto* h=reinterpret_cast<Args*>(Call(0x421290));
    if (h->end==h->begin || h->end-h->begin>100) std::abort();
    std::printf("%u[%s][%s]",unsigned(h->end-h->begin),h->begin->c_str(),h->end[-1].c_str());
}
static void Finish() {
    Destroy(alias);
    Destroy(capture);
    FinishCommands();
}
#include "../console_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    SetupCommands();
    Handler handler(1,Output);
    handler.Add();
    return Run(argc>1?std::atoi(argv[1]):2000);
}
