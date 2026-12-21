#pragma once
#include "statvalues.h"
#include "../perflog_fixture.h"

namespace perf32 {
using namespace stats32;
inline HANDLE WINAPI Open(LPCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES,
                          DWORD mode,DWORD flags,HANDLE) {
    if (access!=GENERIC_WRITE || share!=0 || mode!=CREATE_ALWAYS || flags!=FILE_ATTRIBUTE_NORMAL)
        std::abort();
    perf::filename.clear();
    while (*name) perf::filename.push_back(char(*name++));
    perf::output.clear();
    return &perf::output;
}
inline BOOL WINAPI Close(HANDLE handle) {
    if (handle!=&perf::output) std::abort();
    return TRUE;
}
inline BOOL WINAPI Write(HANDLE handle,LPCVOID data,DWORD n,LPDWORD count,LPOVERLAPPED) {
    if (handle!=&perf::output) std::abort();
    perf::output.append(static_cast<const char*>(data),n);
    *count=n;
    return TRUE;
}

inline __time64_t __cdecl Now(__time64_t*) { return perf::Now(); }
inline void __cdecl FillTime(void* data) { std::memset(data,0,10); }
inline void __cdecl OutputLine(const char* s,...) { perf::Print(s); }
inline void Prepare() {
    PrepareValues();
    // Keep the original date conversions, report writer, FileStream and
    // destructor. Intercept time and I/O at the CRT and Win32 boundaries.
    HookJump(0xf012b6,reinterpret_cast<void*>(Now));
    HookJump(0xf02e5c,reinterpret_cast<void*>(FillTime));
    HookJump(0xf0311f,reinterpret_cast<void*>(_localtime64));
    HookJump(0xf031d0,reinterpret_cast<void*>(_ctime64));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(OutputLine));
    SetImport(0x10c5558,reinterpret_cast<void*>(Open));
    SetImport(0x10c5514,reinterpret_cast<void*>(Write));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
}
struct Tree {
    Engine stats{};
    Tree() {
        Call(0x40b790,{},{P(&stats)});
        *reinterpret_cast<U*>(0x18cb204)=P(&stats);
    }
    ~Tree() {
        *reinterpret_cast<U*>(0x18cb204)=0;
        Call(0x40b8b0,{0,0,0,0,P(&stats)});
    }
};
} // namespace perf32
