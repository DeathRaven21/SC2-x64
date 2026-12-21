// orig32_membufcopy.exe: runs tests/membufcopy_script.inc against the ORIGINAL MemBuffer helpers.
// A slot is the original 0x10-byte MemBuffer {block, count block, begin, end}; results are built in a temporary,
// the slot's old share is released with the original shared_ptr release (0xb5b170, eax = the shared_ptr) and the
// temporary is moved in.
#include "orig32.h"
#include <cstdlib>
struct OBuf { char* px; uint32_t* pn; char* begin; char* end; };
static OBuf g_b[4];
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; return r; }
static void Put(int a, const OBuf& t) { Call(0xb5b170, R(P(&g_b[a]))); g_b[a] = t; }
static void A_copyBytes(int a, const char* bytes, unsigned n) { OBuf t{}; Call(0xb5abb0, R(0, n), {P(&t), P(bytes)}); Put(a, t); }
static void A_copyBuffer(int a, int b) { OBuf t{}; Call(0xb5ad10, R(0, P(&g_b[b]), P(&t))); Put(a, t); }
static void A_sub(int a, int b, unsigned off, unsigned len) { OBuf t{}; Call(0xb5b070, R(0, P(&g_b[b])), {P(&t), off, len}); Put(a, t); }
static void A_drop(int a) { Put(a, OBuf{}); }
static const char* A_block(int s) { return g_b[s].px; }
static const char* A_begin(int s) { return g_b[s].begin; }
static unsigned A_size(int s) { return static_cast<unsigned>(g_b[s].end - g_b[s].begin); }
static long A_count(int s) { return g_b[s].pn ? static_cast<long>(g_b[s].pn[1]) : 0; }
#include "../membufcopy_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
