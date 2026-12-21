// Differential test script for the gpg::MemBuffer<char> helpers: CopyMemBuffer (exe 0xb5abb0, 0xb5ad10) and
// SubBuffer (0xb5b070). Four buffer slots; every step prints all slots: block identity (which slots share a
// block), view offset inside the block, size, owner count and a hash of the viewed bytes.
#include <cstdio>
#include <cstdint>
static uint32_t g_rng = 0x6d656d62u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }
enum { kSlots = 4 };
static int RunScript(int cases) {
    for (int id = 0; id < cases; id++) {
        int op = Rn(8), a = Rn(kSlots), b = Rn(kSlots);
        printf("%d", id);
        if (op < 2) {
            char bytes[48]; int n = Rn(5) ? Rn(48) : 0;
            for (int i = 0; i < n; i++) bytes[i] = static_cast<char>(Rnd());
            printf(" new(%d,%d)", a, n); A_copyBytes(a, bytes, static_cast<unsigned>(n));
        } else if (op < 4) { printf(" copy(%d<-%d)", a, b); A_copyBuffer(a, b); }
        else if (op < 7) {
            unsigned size = A_size(b), off = static_cast<unsigned>(Rn(static_cast<int>(size) + 3)), len = static_cast<unsigned>(Rn(static_cast<int>(size) + 3));
            printf(" sub(%d<-%d,%u,%u)", a, b, off, len); A_sub(a, b, off, len);
        } else { printf(" drop(%d)", a); A_drop(a); }
        for (int s = 0; s < kSlots; s++) {
            int share = -1; for (int o = 0; o < s; o++) if (A_block(o) && A_block(o) == A_block(s)) { share = o; break; }
            unsigned h = 2166136261u; const char* p = A_begin(s); for (unsigned i = 0; i < A_size(s); i++) h = (h ^ static_cast<unsigned char>(p[i])) * 16777619u;
            printf(" [%c%d o%d n%u c%ld #%08x]", A_block(s) ? 'b' : '-', share, A_begin(s) ? static_cast<int>(A_begin(s) - A_block(s)) : -1, A_size(s), A_count(s), h);
        }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
