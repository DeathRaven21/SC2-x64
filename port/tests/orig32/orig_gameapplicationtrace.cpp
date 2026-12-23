#include "classic_locale.h"
#include "bvser.h"
#include "../gameapplicationtrace_fixture.h"

namespace apptrace {
using bvser32::Word;
constexpr U owner=0x18f75e0,mutex=0x18ca44c;
static U atExit,symbolsExit;
static bool opened,initialized;
static U __cdecl FileOpen(const char* path,const char* mode) {
    Check(!opened);
    opened=Open(path,mode);
    return opened?17:0;
}
static U __cdecl FileWrite(const void* data,U size,U count,U file) {
    Check(opened && file==17);
    Append(data,size*count);
    if (nested) {
        nested=false;
        Call(0xc9eb20,{},{1,444,7});
    }
    return count;
}
static U __cdecl FileClose(U file) {
    Check(opened && file==17 && !Word(0x18cad38));
    opened=false;
    return 0;
}
static int __cdecl Exit(U target) {
    if (target==0x109ad70) symbolsExit=target;
    else { Check(target==0xc9ede0);atExit=target; }
    return 0;
}
static void __stdcall Begin(U key) { Check(key==mutex && !initialized);initialized=true; }
static void __stdcall End(U key) { Check(key==mutex && initialized);initialized=false; }
static void __stdcall Lock(U key) { Check(key==mutex && initialized); }
static U __stdcall Ticks(Counter* dst) { *dst=Now();return 1; }
static U __stdcall Rate(Counter* dst) { *dst=Frequency();return 1; }
static U __stdcall Current() { return Thread(); }
static void __cdecl Once(U key,U proc) {
    Check(key==0x18ca4a4 && proc==0x4ce420);
    Call(proc);
}
static U __stdcall Process() { return 16; }
static U __stdcall Options(U) { return 0; }
static U __stdcall Initialize(U,U,U) { return 1; }
static U __stdcall Mark(U,U,U) { return 1; }
static U __stdcall Cleanup(U) { return 1; }
static U __stdcall Lookup(U process,U id,U* displacement,U* symbol) {
    Check(process==16 && symbol[4]==233);
    if (!(id&3)) return 0;
    *displacement=Displacement(id);
    auto name=Name(id);
    std::memcpy(symbol+5,name.c_str(),name.size()+1);
    return 1;
}
static U __stdcall Info(U process,U id,U* offset,U* info) {
    Check(process==16);
    if (id&2) return 0;
    static std::string file;
    file=Source(id);
    info[2]=Line(id);
    info[3]=P(file.c_str());
    *offset=Offset(id);
    return 1;
}
struct Original {
    bool live=false;
    void Insert(U id) {
        if (!live) {
            U state=9;
            Check(Call(0xca2e50,{},{P(&state)})==owner && Word(owner)==9);
            Call(0xca3590,{0,0,0,0,0,owner},{8});
            live=true;
        }
        U end=0,pair[2]{};
        Check(Call(0xca2f20,{P(&end),owner})==P(&end) && end==Word(owner+8));
        Check(Call(0xca2b10,{0,P(&id),0,0,P(pair)})==P(pair));
        Check(pair[0]!=end && Word(pair[0]+8)==id);
        Check(CallSSE(0xca3530,{owner})==0x40800000);
        Entry(id,pair[1]&255,Call(0xca3a80,{owner}),Call(0xca34f0,{owner}),CallF(0xca3500,{owner}));
    }
    Original() {
        bvser32::Redirect();
        HookJump(0x47b920,reinterpret_cast<void*>(Once));
        HookJump(0x4ce8f0,reinterpret_cast<void*>(Capture));
        HookJump(0xf0124c,reinterpret_cast<void*>(FileOpen));
        HookJump(0xf01469,reinterpret_cast<void*>(FileWrite));
        HookJump(0xf00d0b,reinterpret_cast<void*>(FileClose));
        HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
        SetImport(0x10c5468,reinterpret_cast<void*>(Rate));
        SetImport(0x10c5464,reinterpret_cast<void*>(Ticks));
        SetImport(0x10c5588,reinterpret_cast<void*>(Current));
        SetImport(0x10c5494,reinterpret_cast<void*>(Begin));
        SetImport(0x10c5490,reinterpret_cast<void*>(End));
        SetImport(0x10c5488,reinterpret_cast<void*>(Lock));
        SetImport(0x10c5484,reinterpret_cast<void*>(Lock));
        SetImport(0x10c559c,reinterpret_cast<void*>(Process));
        SetImport(0x10c5aa8,reinterpret_cast<void*>(Options));
        SetImport(0x10c5aac,reinterpret_cast<void*>(Initialize));
        SetImport(0x10c555c,reinterpret_cast<void*>(Mark));
        SetImport(0x10c5ab0,reinterpret_cast<void*>(Cleanup));
        SetImport(0x10c5aa0,reinterpret_cast<void*>(Lookup));
        SetImport(0x10c5aa4,reinterpret_cast<void*>(Info));
        Call(0x4ce730);
    }
    void Clear() {
        if (atExit) { Call(atExit);atExit=0; }
        Check(!initialized && !opened && !Word(0x18cad38) && !Word(0x18cad50));
        if (live) {
            Call(0xca2aa0);
            Check(!Word(owner+0x14) && !Word(owner+0x18) && !Word(owner+0x1c));
        }
    }
    void Reset() {
        Clear();
        Check(Call(0xca2a60)==owner && !Word(owner+12) && Word(owner+36)==8 && Word(owner+40)==0x40800000);
        live=true;
        Call(0xc9ee10,{P("test-memory")});
        Check(initialized==opened && bool(atExit)==opened && Word(0x18cad38)==(opened?0xc9eb20u:0u));
    }
    void Event(U op,U bytes,U id) {
        if (opened) Call(Word(0x18cad38),{},{op,bytes,id});
    }
    void Inspect(U key,bool full) {
        U bucket=Call(0xca3540,{P(&key),0,0,0,owner});
        U size=Word(owner+12),count=Word(owner+36);
        std::printf(" %u.%u.%u",count,size,bucket);
        if (full) {
            U sentinel=Word(owner+8),node=Word(sentinel);
            for (U n=0;n<size;++n) {
                Check(node!=sentinel);
                std::printf(" %x",Word(node+8));
                node=Word(node);
            }
            Check(node==sentinel);
        }
    }
    ~Original() {
        Clear();
        Call(0x4ce820);
        if (symbolsExit) Call(symbolsExit);
    }
};
} // namespace apptrace
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return apptrace::Run<apptrace::Original>(argc,argv);
}
