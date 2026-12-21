#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../platfault_script.inc"

namespace faulttest {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static U handler;
static std::string* capture;
static U __stdcall Install(U fn) { handler=fn; return 0; }
static int __stdcall PrepareCall(U window) {
    if (window!=0x77) std::abort();
    Prepare();
    return 1;
}
static U __stdcall Snapshot(U which,U id) {
    if (which!=4 || id) std::abort();
    return 15;
}
static U __stdcall ProcessId() { return 57; }
static U __stdcall ThreadId() { return 91; }
static int __stdcall First(U token,U* entry) {
    if (token!=15 || entry[0]!=28) std::abort();
    // Synthetic current thread only. No other thread may be touched.
    entry[2]=ThreadId();
    entry[3]=ProcessId();
    return 1;
}
static int __stdcall Next(U token,U*) {
    if (token!=15) std::abort();
    return 0;
}
static U __stdcall Unexpected() { std::abort(); }
static U __stdcall ReportCall(const U* pointers,U options) {
    if (options) std::abort();
    Report(Word(pointers[0]),Word(pointers[1]+0xb8));
    return 0;
}
static int __cdecl Print(char* p,size_t n,const char* format,va_list args) {
    int length=_vsnprintf(p,n,format,args);
    if (!capture || length<0 || size_t(length)>=n) std::abort();
    capture->append(p,size_t(length));
    return length;
}
static const char* Name(U code) { return reinterpret_cast<const char*>(Call(0x4cf000,{code})); }
static bool Enabled(int argc,const char* const* argv) {
    Word(0x16875a0)=U(argc);
    Word(0x16875a4)=P(argv);
    return Call(0x4cdd50)&255;
}
static int Handle(int argc,const char* const* argv,U code,U ip,U kind,U address,std::string& out) {
    Word(0x16875a0)=U(argc);
    Word(0x16875a4)=P(argv);
    U record[]={code,0,0,ip,2,kind,address};
    U context[64]{};
    context[0xb8/4]=ip;
    U pointers[]={P(record),P(context)};
    capture=&out;
    auto result=Call(handler,{},{P(pointers)});
    capture=nullptr;
    return int(result);
}
static void Setup() {
    static U application[67]{};
    application[0x108/4]=0x77;
    Word(0x18ca4d8)=P(application);
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xf21edc,reinterpret_cast<void*>(Print));
    // The supplied callback is called as a regular function on local
    // records. No exception is raised or registered with the system.
    SetImport(0x10c5500,reinterpret_cast<void*>(Install));
    SetImport(0x10c58d8,reinterpret_cast<void*>(PrepareCall));
    SetImport(0x10c5510,reinterpret_cast<void*>(Snapshot));
    SetImport(0x10c550c,reinterpret_cast<void*>(First));
    SetImport(0x10c5504,reinterpret_cast<void*>(Next));
    SetImport(0x10c5560,reinterpret_cast<void*>(ProcessId));
    SetImport(0x10c5588,reinterpret_cast<void*>(ThreadId));
    SetImport(0x10c5584,reinterpret_cast<void*>(Unexpected));
    SetImport(0x10c5508,reinterpret_cast<void*>(Unexpected));
    SetImport(0x10c5ac0,reinterpret_cast<void*>(ReportCall));
    Call(0x4cf3c0);
    if (handler!=0x4cf200) std::abort();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    faulttest::Setup();
    faulttest::Run(argc>1 ? std::atoi(argv[1]) : 576);
}
