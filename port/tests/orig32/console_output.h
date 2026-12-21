#pragma once
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace console32 {
using U=uint32_t;
inline bool otherThread;
inline std::vector<U> pending;

inline U __stdcall Current() { return otherThread?2:1; }
inline U __stdcall Open(U access,U inherit,U id) {
    if (access!=0x10 || inherit || id>1) std::abort();
    return id;
}
inline U __stdcall Queue(U proc,U handle,U arg) {
    if (proc!=0x417a70 || handle!=1) std::abort();
    pending.push_back(arg);
    return 1;
}
inline U __stdcall Close(U handle) {
    if (handle!=1) std::abort();
    return 1;
}
inline int __cdecl Printf(char* out,U size,const char* format,va_list args) {
    return _vsnprintf(out,size,format,args);
}
inline void PrepareOutput() {
    SetImport(0x10c5588,reinterpret_cast<void*>(Current));
    SetImport(0x10c5584,reinterpret_cast<void*>(Open));
    SetImport(0x10c5580,reinterpret_cast<void*>(Queue));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    HookJump(0xf21edc,reinterpret_cast<void*>(Printf));
    Call(0x423330);
}
inline void DrainOutput() {
    for (auto arg:pending) Call(0x417a70,{},{arg});
    pending.clear();
}

struct Handler {
    U* vt;
    Handler **prev,**next;
    void (*output)(U index,const char* text);
    U id;
    static void __thiscall Output(Handler* self,const char* text) {
        if (otherThread) std::abort();
        self->output(self->id,text);
    }
    Handler(U index,void (*callback)(U,const char*)) : output(callback),id(index) {
        static U slot=P(reinterpret_cast<const void*>(Output));
        vt=&slot;
        prev=next=reinterpret_cast<Handler**>(&prev);
    }
    Handler(const Handler&)=delete;
    ~Handler() { Remove(); }
    void Add() { Call(0x420a50,{P(this)}); }
    void Remove() { Call(0x420a90,{P(this)}); }
};
} // namespace console32
