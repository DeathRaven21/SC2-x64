#pragma once
// Stand-ins: the once helper (0x47b920: the log object is created directly instead), boost's thread-specific
// storage (0xefbe80 get / 0xefcbd0 set: one thread, one slot), the C runtime's _vsnprintf and atexit. The Win32
// imports GetProcessHeap, HeapAlloc and GetCurrentThreadId are pointed at the real functions.
#include "orig32.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct OVec { uint32_t proxy; MsvcString* first; MsvcString* last; MsvcString* end; };
struct OTarget { uint32_t vt, node; int index; };
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static std::string Str(const MsvcString* s) { return std::string(s->res < 16 ? s->buf : s->ptr, s->size); }
static uint32_t Log() { return *At<uint32_t>(0x18ca788); }

static bool ScriptLine(int target, int category, const std::string& text, const std::vector<std::string>& context, int previous);
static void L_detach(int i);
static void __thiscall StubDtor(OTarget*, int) {}
static void __thiscall StubOnMessage(OTarget* t, int category, MsvcString* text, OVec* context, int previous) {
    std::vector<std::string> ctx;
    for (MsvcString* s = context->first; s != context->last; s++) ctx.push_back(Str(s));
    if (ScriptLine(t->index, category, Str(text), ctx, previous)) L_detach(t->index);
}
static void* g_tss;
static void* __cdecl StubTssGet(void*) { return g_tss; }
static void __cdecl StubTssSet(void*, uint32_t, uint32_t, void* data, int) { g_tss = data; }
static void __cdecl StubOnce(void*, void*) {}
static int __cdecl StubAtexit(void*) { return 0; }
static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }

static uint32_t g_vtable[2];
static OTarget g_targets[4];
static uint32_t g_scopes[6];
[[maybe_unused]] static void L_attach(int i) { g_targets[i] = OTarget{P(g_vtable), 0, i}; Regs r{}; r.ecx = P(&g_targets[i]); r.edi = Log(); Call(0xb7d040, r); }
static void L_detach(int i) { Regs r{}; r.eax = Log(); r.esi = P(&g_targets[i]); Call(0xb7d100, r); }
static void L_open(int s, const char* name) { Regs r{}; r.esi = P(&g_scopes[s]); Call(0xb7d170, r, {P(name)}); }
static void L_close(int s) { Regs r{}; r.esi = P(&g_scopes[s]); Call(0xb7d1b0, r); }
static void L_write(int category, const char* text) { Call(0xb7d1e0, Regs{}, {static_cast<uint32_t>(category), P(text)}); }

static void InitLog() {
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));
    HookJump(0xefdfec, reinterpret_cast<void*>(StubAtexit));
    HookJump(0xefbe80, reinterpret_cast<void*>(StubTssGet));
    HookJump(0xefcbd0, reinterpret_cast<void*>(StubTssSet));
    SetImport(0x10c5594, reinterpret_cast<void*>(GetProcessHeap));   // imports the log's lock and allocation use
    SetImport(0x10c558c, reinterpret_cast<void*>(HeapAlloc));
    SetImport(0x10c5588, reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0xb7ca30);                                                  // creates the log object (0x18ca788)
    HookJump(0x47b920, reinterpret_cast<void*>(StubOnce));
    g_vtable[0] = P(reinterpret_cast<void*>(StubDtor));
    g_vtable[1] = P(reinterpret_cast<void*>(StubOnMessage));
}
