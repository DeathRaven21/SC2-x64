#include "console.h"
#include "classic_locale.h"
#include "perflog.h"

using Node=stats32::Node;
struct Session : perf32::Tree {
    ~Session() {
        // The x86 cache has process lifetime. Start fresh for each tree.
        std::memset(reinterpret_cast<void*>(0x18f78e8),0,9*4);
    }
};

static void Describe(Session&,const char* name) {
    auto* command=console32::FindCommand(name);
    std::printf("%s [%s]\n",command->name,command->help);
}
static Node& Lookup(Session& s,const char* path) { return *stats32::Lookup(s.stats,path); }
static void Execute(Session&,const char* text) { console32::ExecuteCommand(text); }
static void Record(Session& s) { Call(0x419560,{0,0,0,0,P(&s.stats)}); }

// 0x40b6e0 attempts to take the nonrecursive mutex twice. Emulate a
// timeout at the OS boundary to let the x86 removal and cleanup finish.
static stats32::Engine* removing;
static unsigned waits;
static DWORD WINAPI Wait(HANDLE event,DWORD ms) {
    if (!removing || P(event)!=removing->event || ms!=INFINITE ||
        removing->state!=0x80000001u) std::abort();
    ++waits;
    return WAIT_TIMEOUT;
}
static BOOL WINAPI Close(HANDLE h) {
    if (removing) return CloseHandle(h);
    return perf32::Close(h);
}
static void Clear(Session& s,const char* text) {
    waits=0;
    removing=&s.stats;
    Execute(s,text);
    if (waits!=1 || removing->state!=0xc0000000u) std::abort();
    Call(0x40b860,{0,P(&removing->state)});
    if (removing->event) std::abort();
    removing->state=0;
    removing=nullptr;
}
#include "../consolestats_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    perf32::Prepare();
    SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
    SetImport(0x10c55b4,reinterpret_cast<void*>(SetEvent));
    SetImport(0x10c55b8,reinterpret_cast<void*>(CreateEventA));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    for (unsigned i=0;i<4;++i) Call(0x1063210+0x40*i);
    const int result=Exercise(argc>1?std::atoi(argv[1]):500);
    for (unsigned i=4;i>0;--i)
        console32::Destroy(*reinterpret_cast<console32::Command*>(0x1527814+16*(i-1)),0x419df0);
    if (console32::FindCommand("PrintStats")) std::abort();
    console32::FinishCommands();
    return result;
}
