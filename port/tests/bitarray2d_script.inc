// Differential test script for the gpg 2D bit array (exe 0xb5a710 .. 0xb5aa70).
#include <cstdio>
#include <cstdint>
static uint32_t g_rng = 0x2d2d2d2du;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }
static int Coord(int size) { return Rn(size + 12) - 6; }          // also outside the array
static int RunScript(int cases) {
    A_new();
    A_copy();
    const int widths[]{0,1,31,32,33,63,64,65,129};
    const int heights[]{0,1,3,33};
    for (int width:widths) for (int height:heights) {
        A_new(width,height);
        printf("empty %08x ",A_hash());
        A_fill(-1,-1,width+2,height+2,true);
        printf("filled %08x\n",A_hash());
    }
    int w = 40, h = 9;
    A_resize(w, h);
    unsigned cursor = 0;
    for (int id = 0; id < cases; id++) {
        int op = Rn(16);
        printf("%d", id);
        if (op == 0) { w = Rn(4) ? 1 + Rn(90) : Rn(3); h = Rn(5) ? 1 + Rn(14) : Rn(2); printf(" resize(%d,%d)", w, h); A_resize(w, h); }
        else if (op == 1) { printf(" copy"); A_copy(); }
        else if (op < 5) { if (w > 0 && h > 0) { int x = Rn(w), y = Rn(h); bool set = Rn(3) != 0; printf(" %s(%d,%d)", set ? "set" : "clear", x, y); A_setBit(x, y, set); } }
        else if (op < 9) { int x = Coord(w), y = Coord(h), rw = Rn(5) ? Rn(w + 4) : -Rn(4), rh = Rn(5) ? Rn(h + 4) : -Rn(3); bool v = Rn(3) != 0; printf(" fill(%d,%d,%d,%d,%d)", x, y, rw, rh, v); A_fill(x, y, rw, rh, v); }
        else if (op < 13) { int x = Coord(w), y = Coord(h), rw = Rn(5) ? Rn(w + 4) : -Rn(4), rh = Rn(5) ? Rn(h + 4) : -Rn(3); printf(" any(%d,%d,%d,%d)=%d", x, y, rw, rh, A_any(x, y, rw, rh)); }
        else {
            int k = Rn(4), x = -7, y = -7; unsigned c = k == 0 ? cursor : k == 1 ? static_cast<unsigned>(Rn(40)) : 0xffffffffu;
            bool found = A_find(&x, &y, k == 3 ? nullptr : &c);
            printf(" find%d=%d(%d,%d,%u)", k, found, x, y, k == 3 ? 0u : c);
            if (k == 0) cursor = c;
            if (found && Rn(2)) { printf(" clr"); A_setBit(x, y, false); }
        }
        printf(" #%08x/%u\n", A_hash(), A_words());
    }
    printf("done %d cases\n", cases);
    A_destroy();
    return 0;
}
