// Differential test script for gpg::BadRefCast (exe 0xb5c230, 0xb5c310, destructor 0xb5c0f0): the message text.
#include <cstdio>
#include <cstdint>
#include <string>
static uint32_t g_rng = 0x1f2e3d4cu;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static std::string RndText() {
    std::string s; unsigned n = Rnd() % 4 == 0 ? Rnd() % 60 : Rnd() % 14;
    for (unsigned i = 0; i < n; i++) s.push_back(static_cast<char>(' ' + Rnd() % 95));
    return s;
}
static int RunScript(int cases) {
    for (int id = 0; id < cases; id++) {
        std::string prefix = RndText(), a = RndText(), b = RndText();
        const char* p = Rnd() % 3 == 0 ? nullptr : prefix.c_str();
        if (Rnd() & 1) printf("case %d one [%s]\n", id, A_cast1(p, a.c_str()).c_str());
        else printf("case %d two [%s]\n", id, A_cast2(p, a.c_str(), b.c_str()).c_str());
    }
    printf("done %d cases\n", cases);
    return 0;
}
