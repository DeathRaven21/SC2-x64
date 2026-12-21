// Differential test script for the DXT block helpers (exe 0x404750 .. 0x405080), compiled against the 64-bit port and
// against the original code. The including file provides D_expand565, D_encodeAlpha, D_encodeGreen, D_decodeAlpha,
// D_decodeColor, D_decodeBlock and D_alphaAt.
#include <cstdio>
#include <cstdint>
#include <cstring>

static uint32_t g_rng = 0x2545f491u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }
static uint32_t Mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

// 16 byte values with the kinds of spread a real image has: flat, narrow, wide, and with 0 / 255 mixed in
static void Values(unsigned char v[16]) {
    uint32_t kind = Rn(8), base = Rn(256), spread = kind < 3 ? Rn(4) : kind < 6 ? Rn(40) : 256;
    for (int i = 0; i < 16; i++) {
        uint32_t x = spread == 256 ? Rn(256) : base + Rn(spread + 1);
        if (x > 255) x = 255;
        if (kind == 7 || Rn(9) == 0) { uint32_t e = Rn(3); if (e == 0) x = 0; else if (e == 1) x = 255; }
        v[i] = static_cast<unsigned char>(x);
    }
}

static int RunScript(int cases) {
    // every 16-bit colour
    { uint32_t h = 2166136261u; for (uint32_t c = 0; c < 0x10000; c++) h = Mix(h, D_expand565(c));
      printf("expand565 all %08x samples %08x %08x %08x %08x\n", h, D_expand565(0), D_expand565(0xffff), D_expand565(0x1234), D_expand565(0xf81f)); }
    static unsigned char image[4 * 0x200 + 64];
    static unsigned char dxt5[8 * 64];
    for (int id = 0; id < cases; id++) {
        unsigned char v[16];
        // alpha block from a 128-pixel-wide image, and back
        Values(v);
        for (size_t i = 0; i < sizeof image; i++) image[i] = static_cast<unsigned char>(Rnd());
        for (int i = 0; i < 16; i++) image[(i >> 2) * 0x200 + (i & 3) * 4] = v[i];
        uint64_t a = D_encodeAlpha(image);
        unsigned char back[16];
        memset(back, 0xEE, sizeof back);
        D_decodeAlpha(5, back, static_cast<uint32_t>(a), static_cast<uint32_t>(a >> 32));
        printf("%d alpha", id); for (int i = 0; i < 16; i++) printf(" %02x", v[i]);
        printf(" -> %016llx ->", static_cast<unsigned long long>(a)); for (int i = 0; i < 16; i++) printf(" %02x", back[i]); printf("\n");
        // one-channel block with free steps
        Values(v);
        int colStep = 1 + static_cast<int>(Rn(8)), rowStep = 32 + static_cast<int>(Rn(64));
        for (int i = 0; i < 16; i++) image[(i >> 2) * rowStep + (i & 3) * colStep] = v[i];
        uint64_t g = D_encodeGreen(image, colStep, rowStep);
        printf("%d green %d %d", id, colStep, rowStep); for (int i = 0; i < 16; i++) printf(" %02x", v[i]);
        printf(" -> %016llx\n", static_cast<unsigned long long>(g));
        // decoders on arbitrary blocks, every format
        uint32_t lo = Rnd(), hi = Rnd(), colors = Rnd(), indices = Rnd();
        if (Rn(4) == 0) colors = (colors & 0xffffu) * 0x10001u;          // both end colours equal
        if (Rn(4) == 0) lo = (lo & 0xffff00ffu) | ((lo & 0xffu) << 8);    // both end alphas equal
        for (int format = 1; format <= 5; format++) {
            unsigned char alpha[16]; uint32_t px[16], whole[16];
            memset(alpha, 0xEE, sizeof alpha);
            D_decodeAlpha(format, alpha, format == 1 ? colors : lo, format == 1 ? indices : hi);
            D_decodeColor(colors, indices, format, px);
            D_decodeBlock(whole, format, lo, hi, colors, indices);
            uint32_t h1 = 2166136261u, h2 = 2166136261u;
            for (int i = 0; i < 16; i++) { h1 = Mix(h1, px[i]); h2 = Mix(h2, whole[i]); }
            printf("%d f%d %08x %08x %08x %08x a", id, format, lo, hi, colors, indices);
            for (int i = 0; i < 16; i++) printf(" %02x", alpha[i]);
            printf(" c %08x %08x %08x %08x %08x b %08x %08x %08x\n", h1, px[0], px[5], px[10], px[15], h2, whole[3], whole[12]);
        }
        // single texel lookups in a DXT5 image of 4 x 8 blocks
        for (size_t i = 0; i < sizeof dxt5; i++) dxt5[i] = static_cast<unsigned char>(Rnd());
        printf("%d at", id);
        for (int k = 0; k < 8; k++) { unsigned row = Rn(32), col = Rn(16); printf(" %u,%u=%02x", row, col, D_alphaAt(dxt5, row, 64, col)); }
        printf(" null=%02x\n", D_alphaAt(nullptr, Rn(32), 64, Rn(16)));
    }
    printf("done %d cases\n", cases);
    return 0;
}
