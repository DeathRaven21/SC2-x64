// orig32_filestream.exe: runs tests/filestream_script.inc against the ORIGINAL gpg::FileStream code.
// The five kernel32 imports the class uses are pointed at the real functions.
#include "orig32.h"
#include <cstdlib>
#include <cstring>
#include <windows.h>

struct FStream { uint32_t vt, rs, rp, re, ws, wp, we, handle, modes, px, pn, begin, end; };      // 0x34 bytes
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static const char kFile[] = "tmp_filestream_orig.bin";
static Regs Rc(uint32_t ecx) { Regs r{}; r.ecx = ecx; return r; }
static uint32_t Slot(FStream* s, int i) { return At<uint32_t>(s->vt)[i]; }

static FStream* F_open(const char* name, int mode, unsigned options) {
    FStream* s = static_cast<FStream*>(calloc(1, sizeof(FStream)));
    Regs r{}; r.edi = static_cast<uint32_t>(mode);
    Call(0xb81790, r, {P(s), P(name), options});
    return s;
}
static void F_delete(FStream* s) { Call(Slot(s, 0), Rc(P(s)), {0}); free(s); }
static long long F_tell(FStream* s, int mode) { return static_cast<long long>(Call64(Slot(s, 1), Rc(P(s)), {static_cast<uint32_t>(mode)})); }
static long long F_seek(FStream* s, int mode, int origin, long long off) {
    return static_cast<long long>(Call64(Slot(s, 2), Rc(P(s)), {static_cast<uint32_t>(mode), static_cast<uint32_t>(origin), static_cast<uint32_t>(off), static_cast<uint32_t>(static_cast<uint64_t>(off) >> 32)}));
}
static unsigned F_read(FStream* s, char* b, unsigned n) { return Call(Slot(s, 3), Rc(P(s)), {P(b), n}); }
static int F_atEnd(FStream* s) { return Call(Slot(s, 6), Rc(P(s))) & 0xff; }
static int F_write(FStream* s, const char* b, unsigned n) { return Call(Slot(s, 7), Rc(P(s)), {P(b), n}) & 0xff; }
static int F_flush(FStream* s) { return Call(Slot(s, 8), Rc(P(s))) & 0xff; }
static int F_close(FStream* s, int mode) { return Call(Slot(s, 9), Rc(P(s)), {static_cast<uint32_t>(mode)}) & 0xff; }
static void F_state(FStream* s, int* v) {
    v[0] = static_cast<int>(s->modes);
    v[1] = static_cast<int>(s->rp - s->rs); v[2] = static_cast<int>(s->re - s->rs);
    v[3] = static_cast<int>(s->wp - s->ws); v[4] = static_cast<int>(s->we - s->ws);
}

#include "../filestream_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    SetImport(0x10c5368, reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558, reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514, reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550, reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc, reinterpret_cast<void*>(CloseHandle));
    return RunScript(argc > 1 ? atoi(argv[1]) : 3000);
}
