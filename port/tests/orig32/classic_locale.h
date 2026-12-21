#pragma once
#include "orig32.h"
#include <windows.h>
#include <cstdlib>

// The single-threaded differential runner bypasses CRT startup. Seed the
// classic locale, thread data and locks so the original C++ stream code can
// format and parse stream values. Scope this to the lifetime of the loaded image.
class ClassicLocale32 {
    CRITICAL_SECTION* locks_ = reinterpret_cast<CRITICAL_SECTION*>(0x1687350);
    static uint32_t* __cdecl Thread() {
        static uint32_t data[0x214/4]{};
        data[0x68/4]=*reinterpret_cast<uint32_t*>(0x1519ba8);
        data[0x6c/4]=*reinterpret_cast<uint32_t*>(0x1519d88);
        return data;
    }
    static const char* __cdecl Locale(int,const char*) { return "C"; }
    static void* __cdecl DirectPointer(void* value) { return value; }
    static int __cdecl SkipExit(void*) { return 0; }
public:
    ClassicLocale32() {
        static_assert(sizeof(CRITICAL_SECTION)==0x18);
        SetImport(0x10c5484,reinterpret_cast<void*>(LeaveCriticalSection));
        SetImport(0x10c5488,reinterpret_cast<void*>(EnterCriticalSection));
        SetImport(0x10c5490,reinterpret_cast<void*>(DeleteCriticalSection));
        SetImport(0x10c5494,reinterpret_cast<void*>(InitializeCriticalSection));
        for (unsigned i=0;i<4;++i) InitializeCriticalSection(locks_+i);
        *reinterpret_cast<CRITICAL_SECTION**>(0x1519658+13*8)=locks_;
        // Install the original CRT floating-point dispatch table. This
        // process skipped startup, so these pointers are still unencoded.
        HookJump(0xf15729,reinterpret_cast<void*>(DirectPointer));
        Call(0xf06d70);
        HookJump(0xf121f7,reinterpret_cast<void*>(Locale));
        HookJump(0xf15939,reinterpret_cast<void*>(Thread)); // _getptd_noexit, used by errno
        HookJump(0xf159b2,reinterpret_cast<void*>(Thread));
        HookJump(0xf13d38,reinterpret_cast<void*>(std::calloc));
        HookJump(0xbbb7f0,reinterpret_cast<void*>(std::free));
        HookJump(0xefdfec,reinterpret_cast<void*>(SkipExit));
    }
    ClassicLocale32(const ClassicLocale32&)=delete;
    ClassicLocale32& operator=(const ClassicLocale32&)=delete;
    ~ClassicLocale32() {
        for (unsigned i=0;i<4;++i) DeleteCriticalSection(locks_+i);
    }
};
