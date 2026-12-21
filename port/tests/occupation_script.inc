#include <cstdio>
static uint32_t seed = 0xb761e0;
static uint32_t Random() {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
}
static int RunScript(int n) {
    for (int i = 0; i < n; ++i) {
        uint16_t rows[9]{};
        // All 512 outer edge patterns with an open interior. Then isolated
        // checkerboards, diagonal barriers and a spread of open/blocked ratios.
        for (int y = 0; y < 9; ++y) {
            if (i < 512) rows[y] = y == 0 || y == 8 ? i : 511;
            else if (i == 512) rows[y] = (y & 1) ? 0xaa : 0x155;
            else if (i == 513) rows[y] = 511 ^ (1u << y);
            else if (i == 514) rows[y] = 0;
            else if (i == 515) rows[y] = y % 2 ? 0x101 : 0x155;
            else for (int x = 0; x < 9; ++x)
                if (Random() % 17 < static_cast<unsigned>(i % 17)) rows[y] |= 1u << x;
        }
        printf("%d ", i);
        Check(rows);
        putchar('\n');
    }
    return 0;
}
