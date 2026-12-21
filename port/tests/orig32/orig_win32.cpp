#include "orig32.h"
#include <windows.h>
#include <cstdio>
#include <string>
struct Text {
    uint32_t proxy;
    union { char buf[16]; char* ptr; };
    unsigned size, capacity;
};
static std::string Message(unsigned code) {
    Text out{};
    Call(0xb83a80,{0,code},{P(&out)});
    std::string s(out.capacity < 16 ? out.buf : out.ptr,out.size);
    if (out.capacity >= 16) free(out.ptr);
    return s;
}
static void Name(const char* name) { Call(0xb83ba0, {0,P(name)}); }
static void Disable() { Call(0xb83b90); }
#include "../win32_script.inc"
// Observe a zero-flag software exception first. Windows on this machine
// adds 0x80 on native x64 but leaves the flags at zero under WOW64.
static DWORD baseline;
static LONG CALLBACK Observe(EXCEPTION_POINTERS* p) {
    auto* r = p->ExceptionRecord;
    if (r->ExceptionCode == 0xe0421200) {
        baseline = r->ExceptionFlags;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (r->ExceptionCode != 0x406d1388) return EXCEPTION_CONTINUE_SEARCH;
    if (r->NumberParameters != 4) abort();
    auto* info = r->ExceptionInformation;
    Event(r->ExceptionCode,r->ExceptionFlags ^ baseline,info[0],reinterpret_cast<const char*>(info[1]),info[2],info[3]);
    // The runner has no MSVC 2008 runtime exception dispatcher.
    return EXCEPTION_CONTINUE_EXECUTION;
}
static int __cdecl NoExit(void*) { return 0; }
static int __cdecl Format(char* p,size_t n,const char* f,va_list args) { return _vsnprintf(p,n,f,args); }
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5520,(void*)FormatMessageW);
    SetImport(0x10c54d8,(void*)LocalFree);
    SetImport(0x10c5364,(void*)RaiseException);
    auto* observer = AddVectoredExceptionHandler(1,Observe);
    if (!observer) return 3;
    HookJump(0xf21edc,(void*)Format);
    HookJump(0xefdfec,(void*)NoExit);
    RaiseException(0xe0421200,0,0,nullptr);
    int rc = Run();
    RemoveVectoredExceptionHandler(observer);
    return rc;
}
