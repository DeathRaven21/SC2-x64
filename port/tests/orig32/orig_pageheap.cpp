#include "orig32.h"
#include "../pageheap_fixture.h"
#include <windows.h>
#include <cstdarg>

namespace pageheap {
inline U Word(U a) { U v;std::memcpy(&v,reinterpret_cast<void*>(a),4);return v; }
static void __cdecl Event(U freeing,U bytes,void* p) { Note(freeing!=0,bytes,p); }
static int __cdecl Wide(wchar_t* out,U size,const wchar_t* format,U locale,va_list args) {
    Check(!locale && size==256);
    return std::vswprintf(out,size,format,args);
}
struct Original {
    Original() {
        SetImport(0x10c5348,reinterpret_cast<void*>(VirtualAlloc));
        SetImport(0x10c5354,reinterpret_cast<void*>(VirtualFree));
        SetImport(0x10c534c,reinterpret_cast<void*>(InitializeCriticalSectionAndSpinCount));
        SetImport(0x10c5488,reinterpret_cast<void*>(EnterCriticalSection));
        SetImport(0x10c5484,reinterpret_cast<void*>(LeaveCriticalSection));
        HookJump(0xf05d2e,reinterpret_cast<void*>(Wide));
        HookJump(0xf06290,reinterpret_cast<void*>(std::memcpy));
        HookJump(0xf06600,reinterpret_cast<void*>(std::memset));
    }
    ~Original() {
        Call(0xbbca70);
        DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(0x18ca430));
        Check(!!VirtualFree(reinterpret_cast<void*>(Word(0x18ca7c4)),0,MEM_RELEASE));
        Check(!!VirtualFree(reinterpret_cast<void*>(Word(0x18ca7cc)),0,MEM_RELEASE));
    }
    void Observe() {
        U guard=0;
        Call(0xbbb9c0,{0,0,0,0,P(&guard)});Check(guard==1);
        Call(0xbbb9e0,{0,0,0,0,P(&guard)});Check(!guard);
        Call(0xbbb9e0,{0,0,0,0,P(&guard)});Check(!guard);
        Call(0xbbca70,{P(reinterpret_cast<void*>(Event))});
    }
    int Format(wchar_t* text,int code) {
        return int(Call(0xbbb900,{0,0,256},{P(text),0x13a7d44,U(code)}));
    }
    U Index(U n) { return Call(0xbbb950,{},{n}); }
    U Bin(U n) { return Call(0xbbb940,{n}); }
    U BlockSize(U n) { return Call(0xbbb990,{n}); }
    void* Allocate(U n) { return reinterpret_cast<void*>(Call(0xbbb780,{},{n})); }
    void* Zero(U n,U size,U variant) {
        return reinterpret_cast<void*>(Call(variant?0xbbb7c0:0xbbb790,{},{n,size}));
    }
    void* Resize(void* p,U n) { return reinterpret_cast<void*>(Call(0xbbb800,{},{P(p),n})); }
    void* InPlace(void* p,U n) { return reinterpret_cast<void*>(Call(0xbbb8b0,{0,0,0,0,P(p),n})); }
    void* ResizeArray(void* p,U n,U s) {
        return reinterpret_cast<void*>(Call(0xbbb8e0,{},{P(p),n,s}));
    }
    U Size(void* p) { return Call(0xbbb8a0,{},{P(p)}); }
    void Free(void* p) { Call(events&1?0xbbb7f0:0xbbb770,{},{P(p)}); }
    void Stats() {
        U stats[5]{};
        Call(0xbbca20,{0,0,0,0,P(stats)});
        for (auto v:stats) Out(v);
        U tls=Word(P(OrigTlsBlock())+0x18);
        Out(tls && tls!=~U(0)?Word(tls+0x210):0);
    }
    void Detach() {
        Call(0xbbcad0,{},{0,DLL_THREAD_DETACH,0});
        Check(Word(P(OrigTlsBlock())+0x18)==~U(0));
    }
};
} // namespace pageheap
int main(int argc,char** argv) {
    if (!LoadOriginalAllocator(OriginalPath(argc,argv))) return 2;
    return pageheap::Cases<pageheap::Original>(argc,argv);
}
