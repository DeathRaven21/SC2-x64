// orig32_dxt.exe: runs tests/dxt_script.inc against the ORIGINAL DXT block code of the game exe.
#include "orig32.h"
#include <cstdlib>

static uint32_t D_expand565(uint32_t c) { Regs r{}; r.eax = c; return Call(0x404750, r); }                                   // ax = colour
static uint64_t D_encodeAlpha(const unsigned char* src) { return Call64(0x4047a0, Regs{}, {P(src)}); }                        // stack = src
static uint64_t D_encodeGreen(const unsigned char* src, int colStep, int rowStep) {                                           // edx = src, stack = steps
    Regs r{}; r.edx = P(src); return Call64(0x4049c0, r, {static_cast<uint32_t>(colStep), static_cast<uint32_t>(rowStep)});
}
static void D_decodeAlpha(int format, unsigned char* out, uint32_t lo, uint32_t hi) {                                         // eax = format, ecx = out
    Regs r{}; r.eax = static_cast<uint32_t>(format); r.ecx = P(out); Call(0x404bc0, r, {lo, hi});
}
static void D_decodeColor(uint32_t colors, uint32_t indices, int format, uint32_t* out) {                                     // all on the stack
    Call(0x404e10, Regs{}, {colors, indices, static_cast<uint32_t>(format), P(out)});
}
static void D_decodeBlock(uint32_t* out, int format, uint32_t alo, uint32_t ahi, uint32_t colors, uint32_t indices) {         // esi = out, edi = format
    Regs r{}; r.esi = P(out); r.edi = static_cast<uint32_t>(format); Call(0x405020, r, {alo, ahi, colors, indices});
}
static unsigned char D_alphaAt(const unsigned char* data, unsigned row, unsigned pitch, unsigned col) {                       // eax = row, edx = data
    Regs r{}; r.eax = row; r.edx = P(data); return static_cast<unsigned char>(Call(0x405080, r, {pitch, col}));
}

#include "../dxt_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
