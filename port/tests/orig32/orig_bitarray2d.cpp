// orig32_bitarray2d.exe: runs tests/bitarray2d_script.inc against the ORIGINAL gpg 2D bit array.
#include "orig32.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
struct OArr { uint32_t* bits; unsigned words; int width, height; unsigned stride; };
static OArr* g_a = nullptr;
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t edx = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.edx = edx; r.esi = esi; r.edi = edi; return r; }
static uint32_t U(int v) { return static_cast<uint32_t>(v); }
static void A_destroy() {
    if (!g_a) return;
    Call(0xb5a800,R(0,P(g_a)));
    std::free(g_a);
    g_a=nullptr;
}
static void A_new(int w=-1,int h=0) {
    A_destroy();
    g_a=static_cast<OArr*>(std::malloc(sizeof(OArr)));
    std::memset(g_a,0xa5,sizeof(OArr));
    auto result = w<0 ? Call(0xb5a770,R(0,P(g_a))) : Call(0xb5a790,R(P(g_a),U(w)),{U(h)});
    if (result != P(g_a)) std::abort();
    std::printf("new %d %d %u %u %d\n",g_a->width,g_a->height,g_a->stride,g_a->words,g_a->bits!=nullptr);
}
static void A_resize(int w, int h) { Call(0xb5a810, R(0, 0, 0, P(g_a)), {U(w), U(h)}); }
static void A_copy() { OArr* c = static_cast<OArr*>(calloc(1, sizeof(OArr))); Call(0xb5a7c0, R(P(c), 0, 0, 0, P(g_a))); Call(0xb5a800, R(0, P(g_a))); free(g_a); g_a = c; }
static void A_setBit(int x, int y, bool set) { Call(set ? 0xb5a710 : 0xb5a740, R(0, U(x), P(g_a)), {U(y)}); }
static void A_fill(int x, int y, int w, int h, bool v) { Call(0xb5a880, R(U(x), 0, U(y), 0, P(g_a)), {U(w), U(h), v ? 1u : 0u}); }
static bool A_any(int x, int y, int w, int h) { return (Call(0xb5a920, R(U(y), U(w)), {P(g_a), U(x), U(h)}) & 0xff) != 0; }
static bool A_find(int* x, int* y, unsigned* cursor) { return (Call(0xb5a9f0, R(0, 0, 0, 0, P(g_a)), {P(x), P(y), cursor ? P(cursor) : 0}) & 0xff) != 0; }
static unsigned A_words() { return g_a->words; }
static unsigned A_hash() { unsigned v = 2166136261u; for (unsigned i = 0; i < g_a->words; i++) v = (v ^ g_a->bits[i]) * 16777619u; return v; }
#include "../bitarray2d_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
