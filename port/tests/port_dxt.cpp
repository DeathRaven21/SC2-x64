// port64_dxt.exe: runs tests/dxt_script.inc against the 64-bit port of the DXT block helpers.
#include "../src/moho/DxtBlock.h"
#include <cstdint>
#include <cstdlib>

static uint32_t D_expand565(uint32_t c) { return Moho::ExpandColor565(c); }
static uint64_t D_encodeAlpha(const unsigned char* src) { return Moho::EncodeAlphaBlock(src); }
static uint64_t D_encodeGreen(const unsigned char* src, int colStep, int rowStep) { return Moho::EncodeGreenBlock(src, colStep, rowStep); }
static void D_decodeAlpha(int format, unsigned char* out, uint32_t lo, uint32_t hi) { Moho::DecodeAlphaBlock(format, out, lo, hi); }
static void D_decodeColor(uint32_t colors, uint32_t indices, int format, uint32_t* out) { Moho::DecodeColorBlock(colors, indices, format, out); }
static void D_decodeBlock(uint32_t* out, int format, uint32_t alo, uint32_t ahi, uint32_t colors, uint32_t indices) { Moho::DecodeBlock(out, format, alo, ahi, colors, indices); }
static unsigned char D_alphaAt(const unsigned char* data, unsigned row, unsigned pitch, unsigned col) { return Moho::Dxt5AlphaAt(data, row, pitch, col); }

#include "dxt_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
