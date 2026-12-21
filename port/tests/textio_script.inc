// Differential test script for the gpg text reader and writer (exe 0xb83290 .. 0xb83730) over memory streams.
#include <cstdio>
#include <cstdint>
#include <string>
static uint32_t g_rng = 0x74787421u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }
static std::string RndText(int maxLen, bool allowZero) {
    static const char kAlphabet[] = {'\r', '\n', '\r', '\n', 'a', 'b', ' ', '\xff', 0};
    std::string s; int n = Rn(maxLen + 1);
    for (int i = 0; i < n; i++) s.push_back(kAlphabet[Rn(allowZero ? 9 : 8)]);
    return s;
}
static void Hex(const std::string& s) { for (size_t i = 0; i < s.size(); i++) printf("%02x", static_cast<unsigned char>(s[i])); }
static int RunScript(int cases) {
    for (int id = 0; id < cases; id++) {
        printf("%d", id);
        if (Rn(2)) {
            std::string input = RndText(28, true); bool translate = Rn(2) != 0;
            printf(" read%d ", translate); Hex(input);
            A_openReader(input, translate);
            for (int step = 0; step < 40; step++) {
                if (Rn(3) == 0) { std::string line = A_readLine(); printf(" L"); Hex(line); if (line.empty()) break; }
                else { int c = A_readChar(); printf(" %d", c); if (c == -1) break; }
            }
            A_closeReader();
        } else {
            int mode = Rn(8) ? Rn(4) : 4 + Rn(3);
            printf(" write%d", mode);
            A_openWriter(mode, static_cast<unsigned>(1 + Rn(6)));
            int steps = 1 + Rn(8);
            for (int step = 0; step < steps; step++) {
                int k = Rn(5);
                if (k == 0) { char c = RndText(1, true).c_str()[0]; printf(" c%02x", static_cast<unsigned char>(c)); A_writeChar(c); }
                else if (k == 1) { std::string s = RndText(12, true); printf(" b"); Hex(s); A_writeBuffer(s.data(), static_cast<unsigned>(s.size())); }
                else if (k == 2) { std::string s = RndText(24, false); printf(" s"); Hex(s); A_writeString(s.c_str()); }
                else if (k == 3) { std::string s = RndText(10, false); int v = Rn(1000) - 500; printf(" p"); Hex(s); A_printf(v, s.c_str()); }
                else { printf(" nl"); A_newline(); }
            }
            printf(" => "); Hex(A_written());
            A_closeWriter();
        }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
