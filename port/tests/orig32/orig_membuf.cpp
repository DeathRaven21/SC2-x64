// orig32_membuf.exe: runs tests/membuf_script.inc against the ORIGINAL gpg::Stream / gpg::MemBufferStream code.
// Objects are built by the original constructors and driven through their own virtual tables.
#include "orig32.h"
#include <cstdlib>
#include <cstring>

struct OMemBuffer { uint32_t px, pn, begin, end; };
struct MStream { uint32_t vt, rs, rp, re, ws, wp, we; OMemBuffer out, in; };          // 0x3c bytes
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static void Fill(char* p, unsigned n, uint32_t seed);
static uint32_t Fnv(const char* p, unsigned n);
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.edi = edi; return r; }
static uint32_t Slot(MStream* s, int i) { return At<uint32_t>(s->vt)[i]; }
static void Release(OMemBuffer* b) { Call(0x42fcf0, R(P(b))); }                        // ~MemBuffer: eax = this

static MStream* M_newBase() { MStream* s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb831f0, R(0, P(s))); return s; }
static MStream* M_new1(unsigned capacity) { MStream* s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb81f30, R(0, capacity), {P(s)}); return s; }
static MStream* M_new2(unsigned size, unsigned length, uint32_t seed) {
    OMemBuffer b{}; Call(0xb5aa70, R(0, size), {P(&b)}); Fill(At<char>(b.begin), size, seed);
    MStream* s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb82000, R(P(s), P(&b), length));
    Release(&b); return s;
}
static MStream* M_new3(unsigned size, uint32_t seed) {
    OMemBuffer b{}; Call(0xb5aa70, R(0, size), {P(&b)}); Fill(At<char>(b.begin), size, seed);
    MStream* s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb82090, R(P(s), P(&b)));
    Release(&b); return s;
}
static void M_delete(MStream* s) { Call(Slot(s, 0), R(0, P(s)), {0}); free(s); }      // destructor without the delete flag
static long long M_tell(MStream* s, int mode) { return static_cast<long long>(Call64(Slot(s, 1), R(0, P(s)), {static_cast<uint32_t>(mode)})); }
static long long M_seek(MStream* s, int mode, int origin, long long off) {
    return static_cast<long long>(Call64(Slot(s, 2), R(0, P(s)), {static_cast<uint32_t>(mode), static_cast<uint32_t>(origin), static_cast<uint32_t>(off), static_cast<uint32_t>(static_cast<uint64_t>(off) >> 32)}));
}
static unsigned M_read(MStream* s, char* b, unsigned n) { return Call(Slot(s, 3), R(0, P(s)), {P(b), n}); }
static unsigned M_readNB(MStream* s, char* b, unsigned n) { return Call(Slot(s, 4), R(0, P(s)), {P(b), n}); }
static void M_unget(MStream* s, int c) { Call(Slot(s, 5), R(0, P(s)), {static_cast<uint32_t>(c)}); }
static int M_atEnd(MStream* s) { return Call(Slot(s, 6), R(0, P(s))) & 0xff; }
static int M_write(MStream* s, const char* b, unsigned n) { return Call(Slot(s, 7), R(0, P(s)), {P(b), n}) & 0xff; }
static int M_flush(MStream* s) { return Call(Slot(s, 8), R(0, P(s))) & 0xff; }
static int M_close(MStream* s, int mode) { return Call(Slot(s, 9), R(0, P(s)), {static_cast<uint32_t>(mode)}) & 0xff; }
static uint32_t M_state(MStream* s, int* v) {
    v[0] = static_cast<int>(s->rp - s->rs); v[1] = static_cast<int>(s->re - s->rs);
    v[2] = static_cast<int>(s->wp - s->ws); v[3] = static_cast<int>(s->we - s->ws);
    v[4] = static_cast<int>(s->out.end - s->out.begin);
    return Fnv(At<char>(s->rs), static_cast<unsigned>(v[1]));
}

#include "../membuf_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
