// See DxtBlock.h. EncodeAlphaBlock was transcribed from the disassembly: the decomp lost the operands of its
// 64-bit shifts. The two index tables are the bytes at 0x133a888 and 0x133a890 of the exe.
#include "DxtBlock.h"
#include <cstddef>

namespace Moho {

// 0x404750 (ax = color): R5G6B5 to A8R8G8B8, alpha 0xff, the low bits filled with the top bits of each channel.
// The same expansion is inlined twice in DecodeColorBlock.
unsigned ExpandColor565(unsigned color) {
    unsigned r = (color >> 11) & 0x1f, g = (color >> 5) & 0x3f, b = color & 0x1f;
    return 0xff000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}

// 0x4047a0 (stack = src; result in edx:eax): build a DXT5 alpha block from a 4x4 block of bytes.
// The 16 input bytes are 4 apart within a row and the rows are 0x200 apart (a 128-pixel-wide 32-bit image).
// 0 and 255 always get the two fixed codes (6 and 7); the other values are spread over 6 levels between the
// smallest and the largest of them.
unsigned long long EncodeAlphaBlock(const unsigned char* src) {
    static const unsigned char kIndex[6] = {0, 2, 3, 4, 5, 1};          // 0x133a888
    unsigned mn = 0xff, mx = 0;
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++) {
            unsigned v = src[row * 0x200 + col * 4];
            if (v != 0 && v != 0xff) {
                if (v < mn) mn = v;
                if (v > mx) mx = v;
            }
        }
    unsigned long long bits;
    unsigned range;
    if (mn > mx) {                       // nothing but 0 and 255
        bits = 0xff00;
        range = 0;
    } else {
        if (mn == mx) ++mx;
        bits = (mx << 8) | mn;
        range = mx - mn;
    }
    int shift = 16;
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++) {
            unsigned v = src[row * 0x200 + col * 4];
            unsigned idx;
            if (v == 0) idx = 6;
            else if (v == 0xff) idx = 7;
            else idx = kIndex[((v - mn) * 10 + range) / (range * 2)];
            bits |= static_cast<unsigned long long>(idx) << shift;
            shift += 3;
        }
    return bits;
}

// 0x4049c0 (edx = src, stack = colStep, rowStep; result in edx:eax). Referenced by nothing in the exe.
// Packs one byte channel of a 4x4 block as a DXT1 colour block that only uses green: both end values are cut to
// 6 bits, then every value gets a 2-bit index. The original limits the level to 4 where the table has entries
// 0..3, so a value above the 6-bit maximum reads the byte behind the table (0x0a) and spills into the next index.
// That is kept as it is.
unsigned long long EncodeGreenBlock(const unsigned char* src, int colStep, int rowStep) {
    static const unsigned char kIndex[5] = {1, 3, 2, 0, 0x0a};          // 0x133a890 (4 entries) + the byte after it
    int mn = 0xff, mx = 0;
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++) {
            int v = src[static_cast<ptrdiff_t>(row) * rowStep + static_cast<ptrdiff_t>(col) * colStep];
            if (mn >= v) mn = v;
            if (mx < v) mx = v;
        }
    int hi = (mx & 0xfc) | (mx >> 6);
    int lo = (mn & 0xfc) | (mn >> 6);
    if (hi == lo) {
        if (lo != 0) lo = 0;
        else hi = 0xff;
    }
    int range = hi - lo;
    unsigned bits = 0;
    int shift = 0;
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++) {
            int v = src[static_cast<ptrdiff_t>(row) * rowStep + static_cast<ptrdiff_t>(col) * colStep];
            int q = (range + (v - lo) * 6) / (range * 2);
            if (q >= 4) q = 4;
            if (q < 0) q = 0;
            bits |= static_cast<unsigned>(kIndex[q]) << shift;
            shift += 2;
        }
    unsigned low = ((static_cast<unsigned>(lo & 0xfc) << 16) | static_cast<unsigned>(hi & 0xfc)) * 8;
    return (static_cast<unsigned long long>(bits) << 32) | low;
}

// 0x404bc0 (eax = format, ecx = out, stack = lo, hi): the 16 alpha values of a block.
// Format 1 takes the colour block itself (transparent where a 3-colour block uses index 3); formats 2..5 take
// the 8-byte alpha block. Any other format writes nothing.
void DecodeAlphaBlock(int format, unsigned char* out, unsigned lo, unsigned hi) {
    switch (format) {
    case 1:
        if ((lo & 0xffffu) > (lo >> 16)) {
            for (int i = 0; i < 16; i++) out[i] = 0xff;
            return;
        }
        for (int i = 0; i < 16; i++) {
            out[i] = (hi & 3u) == 3u ? 0 : 0xff;
            hi >>= 2;
        }
        return;
    case 2:
    case 3:
        for (int i = 0; i < 16; i++) {
            unsigned n = lo & 0xfu;
            out[i] = static_cast<unsigned char>(n << 4 | n);
            lo = lo >> 4 | hi << 28;
            hi >>= 4;
        }
        return;
    case 4:
    case 5: {
        unsigned char a[8];
        unsigned a0 = lo & 0xffu, a1 = (lo >> 8) & 0xffu;
        unsigned bitsLo = lo >> 16 | hi << 16, bitsHi = hi >> 16;
        a[0] = static_cast<unsigned char>(a0);
        a[1] = static_cast<unsigned char>(a1);
        if (a1 < a0) {
            a[2] = static_cast<unsigned char>((a1 + 3 + a0 * 6) / 7);
            a[3] = static_cast<unsigned char>((a0 * 5 + 3 + a1 * 2) / 7);
            a[4] = static_cast<unsigned char>((a1 * 3 + 3 + a0 * 4) / 7);
            a[5] = static_cast<unsigned char>((a0 * 3 + 3 + a1 * 4) / 7);
            a[6] = static_cast<unsigned char>((a1 * 5 + 3 + a0 * 2) / 7);
            a[7] = static_cast<unsigned char>((a0 + 3 + a1 * 6) / 7);
        } else {
            a[2] = static_cast<unsigned char>((a1 + 2 + a0 * 4) / 5);
            a[3] = static_cast<unsigned char>((a0 * 3 + 2 + a1 * 2) / 5);
            a[4] = static_cast<unsigned char>((a1 * 3 + 2 + a0 * 2) / 5);
            a[5] = static_cast<unsigned char>((a0 + 2 + a1 * 4) / 5);
            a[6] = 0;
            a[7] = 0xff;
        }
        for (int i = 0; i < 16; i++) {
            out[i] = a[bitsLo & 7u];
            bitsLo = bitsLo >> 3 | bitsHi << 29;
            bitsHi >>= 3;
        }
        return;
    }
    default:
        return;
    }
}

// 0x404e10 (stack = colors, indices, format, out): the 16 colours of a block as A8R8G8B8.
// colors holds the two R5G6B5 end colours (first in the low half). The 3-colour mode (third colour the average,
// fourth all zero) is only used for format 1 when the first colour is not the larger one.
void DecodeColorBlock(unsigned colors, unsigned indices, int format, unsigned* out) {
    unsigned pal[4];
    pal[0] = ExpandColor565(colors & 0xffffu);
    pal[1] = ExpandColor565(colors >> 16);
    pal[2] = 0;
    pal[3] = 0;
    if (pal[1] < pal[0] || format != 1) {
        for (int s = 0; s < 32; s += 8) {
            unsigned c0 = (pal[0] >> s) & 0xffu, c1 = (pal[1] >> s) & 0xffu;
            pal[2] |= (((c1 + 1 + c0 * 2) / 3) & 0xffu) << s;
            pal[3] |= (((c0 + 1 + c1 * 2) / 3) & 0xffu) << s;
        }
    } else {
        for (int s = 0; s < 32; s += 8) {
            unsigned c0 = (pal[0] >> s) & 0xffu, c1 = (pal[1] >> s) & 0xffu;
            pal[2] |= (((c0 + 1 + c1) / 2) & 0xffu) << s;
        }
    }
    for (int i = 0; i < 16; i++) {
        out[i] = pal[indices & 3u];
        indices >>= 2;
    }
}

// 0x405020 (esi = out, edi = format, stack = alphaLo, alphaHi, colors, indices). Referenced by nothing in the exe.
// Colours first; for every format except 1 the alpha byte is then replaced by the decoded alpha block.
void DecodeBlock(unsigned* out, int format, unsigned alphaLo, unsigned alphaHi, unsigned colors, unsigned indices) {
    DecodeColorBlock(colors, indices, format, out);
    if (format != 1) {
        unsigned char alpha[16];
        DecodeAlphaBlock(format, alpha, alphaLo, alphaHi);
        for (int i = 0; i < 16; i++) out[i] = (out[i] & 0x00ffffffu) | (static_cast<unsigned>(alpha[i]) << 24);
    }
}

// 0x405080 (eax = row, edx = data, stack = pitch, col): the alpha of one texel of a DXT5 image.
// pitch is the byte size of one row of blocks; blocks are 16 bytes. No data gives 0.
unsigned char Dxt5AlphaAt(const unsigned char* data, unsigned row, unsigned pitch, unsigned col) {
    if (data == nullptr) return 0;
    const unsigned char* block = data + static_cast<size_t>((row >> 2) * pitch) + static_cast<size_t>((col >> 2) << 4);
    unsigned lo = block[0] | block[1] << 8 | block[2] << 16 | static_cast<unsigned>(block[3]) << 24;
    unsigned hi = block[4] | block[5] << 8 | block[6] << 16 | static_cast<unsigned>(block[7]) << 24;
    unsigned char alpha[16];
    DecodeAlphaBlock(5, alpha, lo, hi);
    return alpha[(col & 3u) + 4 * (row & 3u)];
}

} // namespace Moho
