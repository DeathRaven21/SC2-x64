#include <climits>
// The supplied source changes between invalidations. Printing the reads checks
// the exact order and whether work is repeated on a partial update.
static unsigned generation;
static void ReadBlock(int x, int y, uint16_t* rows) {
    printf(" @%d,%d", x, y);
    unsigned a = (x * 31 + y * 19 + generation) % 19;
    for (int i = 0; i < 9; ++i) {
        a = a * 1664525u + 1013904223u;
        rows[i] = ((a >> 11) | (a >> 20)) & 511;
    }
}
static unsigned rng = 0xb7b030;
static unsigned Pick(unsigned n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
static void Show(Rect r) { printf(" [%d,%d,%d,%d]", r.x0,r.y0,r.x1,r.y1); }
static int RunScript(int n) {
    for (int level = 1; level <= 3; ++level) {
        int width = level == 1 ? 301 : 111, height = level == 1 ? 25 : 83;
        Map m(width, height, level, {-1,-3,2,1});
        printf("map %d %d %d\n", level, m.Width(), m.Height());
        for (int i = 0; i < n; ++i) {
            int l = 1 + Pick(level);
            int x = Pick(width), y = Pick(height);
            int tx = x >> (l*2+1), ty = y >> (l*2+1);
            Rect r{x-2, y-3, x+int(Pick(24)+1), y+int(Pick(28)+1)};
            Show(m.Cells(l,x,y)); Show(m.Cells(l,r)); Show(m.Indices(l,x,y)); Show(m.Indices(l,r));
            int budget = int(Pick(105)) - 4;
            if (i % 61 == 0 || i == n-1) budget = INT_MAX;
            int op = budget == INT_MAX ? 0 : Pick(7);
            printf(" %d:%d", op,budget);
            if (op < 3) m.Update(budget);
            else if (op == 3) {
                bool ok = m.Ensure(tx,ty,l,budget);
                printf(" ok%d", ok);
            } else if (op == 4) m.Force(tx,ty,l);
            else { ++generation; m.Invalidate(r); }
            printf(" rem%d done%d cursor%u", budget, m.Done(), m.Cursor());
            for (int k = 1; k <= level; ++k) {
                const auto& d = m.Dirty(k);
                uint32_t acc = 0;
                for (unsigned j = 0; j < d.mWords; ++j) acc = acc * 31 + d.mBits[j];
                for (int yy = 0; yy < d.mHeight; ++yy)
                    for (int xx = 0; xx < d.mWidth; ++xx)
                        acc = acc * 31 + m.At(k,xx,yy).Hash();
                printf(" %08x", acc);
            }
            putchar('\n');
        }
    }
    return 0;
}
