// Compare metadata, wire bytes and loading independent bytes. Arbitrary bit
// patterns include zeros, infinities, denormals and both kinds of NaN.
static unsigned seed = 0xb70270;
static unsigned NextWord() {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
}
static int RunScript(int n) {
    for (int k = 0; k < 2; ++k) Metadata(k);
    for (int i = 0; i < n; ++i) {
        uint32_t in[] = {NextWord(), NextWord(), NextWord(), NextWord()};
        if (i <= 1) { in[0] = 0x80000000; in[1] = 0x7f810001; in[2] = 0xff800000; in[3] = 1; }
        uint32_t wire[4]{}, loaded[4]{};
        Save(i % 2, in, wire);
        Load(i % 2, in, loaded);
        printf("%d", i);
        for (auto v : wire) printf(" %08x", v);
        for (auto v : loaded) printf(" %08x", v);
        printf("\n");
    }
    return 0;
}
