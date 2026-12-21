// DXT (S3TC) 4x4 block helpers: literal 64-bit port of exe 0x404750 .. 0x405080.
// The exe has no names for these functions; the names here describe what they do.
// Formats are numbered as in the exe: 1 = DXT1, 2/3 = DXT2/3 (4-bit alpha), 4/5 = DXT4/5 (interpolated alpha).
// Who uses what in the original: EncodeAlphaBlock is called from 0x429ab0, Dxt5AlphaAt from 0x44d870 and 0x44db30.
// DecodeColorBlock is only reached through DecodeBlock, and DecodeBlock, EncodeGreenBlock and ExpandColor565 are
// referenced by nothing in the exe; they are ported and tested all the same because their code is there.
#pragma once

namespace Moho {

unsigned ExpandColor565(unsigned color);                                                    // 0x404750
unsigned long long EncodeAlphaBlock(const unsigned char* src);                              // 0x4047a0
unsigned long long EncodeGreenBlock(const unsigned char* src, int colStep, int rowStep);    // 0x4049c0
void DecodeAlphaBlock(int format, unsigned char* out, unsigned lo, unsigned hi);            // 0x404bc0
void DecodeColorBlock(unsigned colors, unsigned indices, int format, unsigned* out);        // 0x404e10
void DecodeBlock(unsigned* out, int format, unsigned alphaLo, unsigned alphaHi, unsigned colors, unsigned indices);   // 0x405020
unsigned char Dxt5AlphaAt(const unsigned char* data, unsigned row, unsigned pitch, unsigned col);                     // 0x405080

} // namespace Moho
