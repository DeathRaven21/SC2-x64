// One record per message. Hex keeps CR, LF, embedded NULs and high bytes observable.
#include <cstdio>
static unsigned seed = 0x1574bfcu;
static unsigned Next(unsigned n) {
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) % n;
}
static std::string RandomText(unsigned max) {
    static const char chars[] = "a0.bCd \n\r\n:\0\xfe";
    std::string s;
    for (unsigned i = Next(max); i; --i) s += chars[Next(sizeof(chars) - 1)];
    return s;
}
static int RunScript(int count) {
    const std::string fixed[] = {"", "\n", "a\n", "\n\n", "\r\n", "a\n\nb\n", "0123456789abcdef\nlong line 0123456789",
                                 std::string("a\0b", 3)};
    for (int i = 0; i < count; ++i) {
        std::vector<std::string> scopes(Next(7));
        for (auto& s : scopes) s = RandomText(40);
        const std::string text = i < 8 ? fixed[i] : RandomText(125);
        const unsigned prev = Next(static_cast<unsigned>(scopes.size()) + 1);
        const bool failSync = Next(10) == 0;
        const unsigned flags = i % 4;
        const unsigned category = Next(4);
        const auto result = Render(category, text, scopes, prev, flags, failSync);
        printf("%d %d %d %d %d ", i, result.attached, result.deleted, result.syncs, result.bad);
        for (unsigned char c : result.bytes) printf("%02x", static_cast<unsigned>(c));
        putchar('\n');
    }
    return 0;
}
