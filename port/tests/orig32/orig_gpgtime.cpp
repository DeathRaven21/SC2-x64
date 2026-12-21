// orig32_gpgtime.exe: runs tests/gpgtime_script.inc against the ORIGINAL gpg timing code (exe 0xb81330 .. 0xb81690).
// The import slots of QueryPerformanceCounter (0x10c5464) and QueryPerformanceFrequency (0x10c5468) point at the
// script's stand-ins.
#include "orig32.h"
#include <cstdlib>
#include <cstring>

template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static uint32_t Lo(int64_t v) { return static_cast<uint32_t>(v); }
static uint32_t Hi(int64_t v) { return static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32); }
static uint32_t Bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

static void T_reset() { *At<int64_t>(0x18ca790) = 0; }
static int64_t T_ticks() { return static_cast<int64_t>(Call64(0xb81330)); }
static double T_toMs(int64_t t) { return CallF(0xb81410, Regs{}, {Lo(t), Hi(t)}); }
static int64_t T_toUs(int64_t t) { return static_cast<int64_t>(Call64(0xb81450, Regs{}, {Lo(t), Hi(t)})); }
static int64_t T_secToTicks(float s) { return static_cast<int64_t>(Call64(0xb814e0, Regs{}, {Bits(s)})); }
static int64_t T_msToTicks(float s) { return static_cast<int64_t>(Call64(0xb81520, Regs{}, {Bits(s)})); }
static int64_t T_usToTicks(int64_t us) { return static_cast<int64_t>(Call64(0xb81560, Regs{}, {Lo(us), Hi(us)})); }
static int64_t g_timer;
static void T_timerReset() { Regs r{}; r.esi = P(&g_timer); Call(0xb81610, r); }
static int64_t T_timerElapsed() { Regs r{}; r.esi = P(&g_timer); return static_cast<int64_t>(Call64(0xb81620, r)); }
static int64_t T_sinceLast() { return static_cast<int64_t>(Call64(0xb81630)); }
static int64_t T_start() { return *At<int64_t>(Call(0xb81660)); }

#include "../gpgtime_script.inc"

static int __stdcall StubCounter(int64_t* out) { *out = g_counter; return 1; }
static int __stdcall StubFrequency(int64_t* out) { *out = g_frequency; return 1; }

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    SetImport(0x10c5464, reinterpret_cast<void*>(StubCounter));
    SetImport(0x10c5468, reinterpret_cast<void*>(StubFrequency));
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
