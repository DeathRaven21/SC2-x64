// Differential test script for gpg MD5 (exe 0xb7f3f0 .. 0xb7fda0). Three contexts; after every step the whole
// context is shown as a hash of its fields (state, buffer bytes below the count, count, total), since Final leaves
// its padding in the buffer and the context stays usable.
#include <cstdio>
#include <cstdint>
#include <cstring>
static uint32_t g_rng = 0x6d643521u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }
static void Show(int c) {
    TCtx* x = A_ctx(c);
    unsigned h = 2166136261u; for (int i = 0; i < 64; i++) h = (h ^ x->mBuffer[i]) * 16777619u;
    printf(" [%08x %08x %08x %08x n%u t%llu b%08x]", x->mState[0], x->mState[1], x->mState[2], x->mState[3], x->mCount, static_cast<unsigned long long>(x->mTotal), h);
}
static int RunScript(int cases) {
    static unsigned char data[700];
    for (int c = 0; c < 3; c++) { memset(A_ctx(c), 0, 0x60); A_init(c); }
    // RFC 1321 test vectors first
    static const char* const kVectors[] = {"", "a", "abc", "message digest", "abcdefghijklmnopqrstuvwxyz", "12345678901234567890123456789012345678901234567890123456789012345678901234567890"};
    for (int v = 0; v < 6; v++) {
        uint32_t d[4]; A_init(0); A_update(0, kVectors[v], static_cast<unsigned>(strlen(kVectors[v]))); A_final(0, d);
        printf("rfc%d %s ", v, A_hex(d).c_str()); for (int i = 0; i < 16; i++) printf("%02x", reinterpret_cast<unsigned char*>(d)[i]); printf("\n");
    }
    for (int id = 0; id < cases; id++) {
        int c = Rn(3), op = Rn(10);
        printf("%d c%d", id, c);
        if (op == 0) { printf(" init"); A_init(c); }
        else if (op < 8) {
            static const int kSizes[] = {0, 1, 7, 8, 9, 55, 56, 57, 63, 64, 65, 127, 128, 129};
            unsigned n = Rn(3) ? static_cast<unsigned>(kSizes[Rn(14)]) : static_cast<unsigned>(Rn(700));
            for (unsigned i = 0; i < n; i++) data[i] = static_cast<unsigned char>(Rnd());
            printf(" update %u", n); A_update(c, data, n);
        } else {
            uint32_t d[4]; A_final(c, d);
            printf(" final %s %08x%08x%08x%08x", A_hex(d).c_str(), d[0], d[1], d[2], d[3]);
        }
        Show(c);
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
