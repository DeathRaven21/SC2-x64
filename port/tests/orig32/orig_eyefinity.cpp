#include "classic_locale.h"
#include "../eyefinity_fixture.h"
#include <cstdarg>
namespace monitors {
using U=uint32_t;
static U& At(U addr) { return *reinterpret_cast<U*>(addr); }
static int __stdcall Enumerate(const wchar_t* name,unsigned i,DISPLAY_DEVICEW* d,U flags) {
    Check(!name && !flags && d->cb==0x348);
    unsigned f=0;
    bool ok=Flags(i,f);
    d->StateFlags=f;
    return ok;
}
static void* __stdcall Open(const wchar_t* name) { return LoadDriver(name); }
static Entry __stdcall Find(void* module,const char* name) { return LookupDriver(module,name); }
static int __stdcall Close(void* module) { UnloadDriver(module);return 1; }
static void __cdecl Log(const char* format,...) {
    va_list args;
    va_start(args,format);
    std::printf("[");
    std::vprintf(format,args);
    std::printf("]");
    va_end(args);
}
static void Setup() {
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    SetImport(0x10c58a4,reinterpret_cast<void*>(Enumerate));
    SetImport(0x10c54cc,reinterpret_cast<void*>(Open));
    SetImport(0x10c54c8,reinterpret_cast<void*>(Find));
    SetImport(0x10c54c4,reinterpret_cast<void*>(Close));
}
struct Original {
    Original() { Check(Call(0x539690)==0x18cf224); }
    void Init(const char** args) {
        At(0x16875a0)=2;
        At(0x16875a4)=P(args);
        Call(0x539700);
        // x86 early exits after LoadLibrary and Control_Create leak
        // the session. Clear the stand-in for the next iteration.
        if (issue>=2 && issue<=6) openModules=controllers=0;
        if (failedInfo) { std::free(failedInfo); failedInfo=nullptr; }
        Check(!controllers && !openModules);
    }
    void Print() {
        int width=-1,height=-1;
        Call(0x539a00,{0,P(&width)},{P(&height)});
        Show(Call(0x539680)&255,At(0x18cf224)>>8&255,At(0x18cf228),At(0x18cf22c),
            *reinterpret_cast<EyefinityGrid*>(0x18cf230),reinterpret_cast<EyefinityPanel*>(At(0x18cf248)),
            At(0x18cf24c),At(0x18cf250),width,height);
    }
    void Reset() { Call(test&1 ? 0x539980 : 0x5396f0); }
};
} // namespace monitors
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    monitors::Setup();
    return monitors::Run<monitors::Original>(argc>1 ? std::atoi(argv[1]) : 1024);
}
