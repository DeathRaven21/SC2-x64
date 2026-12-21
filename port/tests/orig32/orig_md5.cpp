// orig32_md5.exe: runs tests/md5_script.inc against the ORIGINAL gpg MD5.
#include "orig32.h"
#include <cstdlib>
struct TCtx { uint32_t mState[4]; unsigned char mBuffer[64]; uint32_t mCount, mPad54; uint64_t mTotal; };
static TCtx g_c[3];
static Regs R(uint32_t eax = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.esi = esi; r.edi = edi; return r; }
static TCtx* A_ctx(int c) { return &g_c[c]; }
static void A_init(int c) { Call(0xb7f3f0, R(P(&g_c[c]))); }
static void A_update(int c, const void* p, unsigned n) { Call(0xb7f420, R(n, P(&g_c[c])), {P(p)}); }
static void A_final(int c, uint32_t* d) { Call(0xb7fcd0, R(0, P(&g_c[c]), P(d))); }
#include <string>
static std::string A_hex(const uint32_t* d) {
    struct { uint32_t proxy; union { char buf[16]; char* ptr; }; unsigned size, capacity; } s{};
    Call(0xb7f320, {}, {P(d), P(&s)});
    std::string out(s.capacity < 16 ? s.buf : s.ptr, s.size);
    Regs r{};
    r.ecx = P(&s);
    Call(0x4034a0, r);
    return out;
}
#include "../md5_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
