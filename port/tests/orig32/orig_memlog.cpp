// orig32_memlog.exe: runs tests/memlog_script.inc against the ORIGINAL code of the game exe (0x406120 .. 0x406340).
// Redirected: the C runtime's _vsnprintf (to this process's), and to the script's stand-ins the once-helper 0x47b920 (does nothing; the
// log buffer pointer at 0x18ca788 is set to a fixed non-null value instead) and the log write 0xb7cc40.
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };   // the exe's std::string
static const char* Chars(const MsvcString* s) { return s->res < 16 ? s->buf : s->ptr; }
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }

struct Scope { unsigned char bytes[0x60]; };       // the 32-bit object is 0x54 bytes
static void M_init() { Call(0x406120); }
static void M_push() { Call(0x406170); }
static void M_pop() { Call(0x406210); }
static Scope* M_new(const char* format) {
    MsvcString f; memset(&f, 0, sizeof f);
    Regs r{}; r.ecx = P(&f); Call(0x4058a0, r, {P(format)});                   // std::string(const char*): ecx = this
    Scope* s = static_cast<Scope*>(calloc(1, sizeof(Scope)));                  // zeroed: the constructor leaves +0x1c..+0x50 untouched
    Call(0x4062e0, Regs{}, {P(s), P(&f)});                                     // stack = this, &format
    Regs d{}; d.ecx = P(&f); Call(0x4034a0, d);                                // ~std::string: ecx = this
    return s;
}
static void M_setStat(Scope* s, int v) { memcpy(s->bytes + 0x38, &v, 4); }     // statistics block + 0x1c
static void M_delete(Scope* s) { Call(0x406340, Regs{}, {P(s)}); free(s); }    // destructor: stack = this
static int M_depth() { return *At<int>(0x18caf90); }
static int M_width() { return *At<int>(0x18caf94); }
static void M_indent(unsigned* len, unsigned* hash) {
    const MsvcString* s = At<MsvcString>(0x18caf74);
    uint32_t h = 2166136261u; const char* c = Chars(s);
    for (uint32_t i = 0; i < s->size; i++) h = (h ^ static_cast<unsigned char>(c[i])) * 16777619u;
    *len = s->size; *hash = h;
}

#include "../memlog_script.inc"

static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }
static void __cdecl StubOnce(int*, void*) {}
static void __stdcall StubLogWrite(void*, int category, const char* text) { LogLine(category, text); }   // 0xb7cc40 pops its own arguments

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));          // C runtime _vsnprintf -> this process's
    HookJump(0x47b920, reinterpret_cast<void*>(StubOnce));
    HookJump(0xb7cc40, reinterpret_cast<void*>(StubLogWrite));
    *At<uint32_t>(0x18ca788) = 0x00c0ffee;                                     // "the log buffer exists"
    return RunScript(argc > 1 ? atoi(argv[1]) : 2000);
}
