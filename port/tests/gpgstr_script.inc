// Differential test script for the gpg string helpers (exe 0xb80240 .. 0xb81020).
// The including file provides the S_ adapters. Strings are random bytes (ASCII, valid UTF-8 and broken UTF-8).
// Formatting is tested with %d %u %x %c %s only: floating-point formatting in the original C runtime needs start-up
// state the harness does not set up.
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

static uint32_t g_rng = 0x51ed270bu;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static void Hex(const char* tag, const std::string& s) {
    printf(" %s=%u:", tag, static_cast<unsigned>(s.size()));
    for (unsigned char c : s) printf("%02x", c);
}

static std::string RandText(uint32_t maxLen) {
    static const char kAscii[] = "abcXYZ_019 \t\r\n*?.x-/\\%";
    std::string s;
    uint32_t n = Rn(maxLen + 1), kind = Rn(4);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t k = kind == 3 ? Rn(3) : kind;
        if (k == 0) s.push_back(kAscii[Rn(sizeof kAscii - 1)]);
        else if (k == 1) {                                                   // a valid 1..3 byte character
            uint32_t c = 1 + Rn(Rn(2) ? 0x7ff : 0xffff);
            if (c < 0x80) s.push_back(static_cast<char>(c));
            else if (c < 0x800) { s.push_back(static_cast<char>(0xc0 | (c >> 6))); s.push_back(static_cast<char>(0x80 | (c & 0x3f))); }
            else { s.push_back(static_cast<char>(0xe0 | (c >> 12))); s.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3f))); s.push_back(static_cast<char>(0x80 | (c & 0x3f))); }
        } else s.push_back(static_cast<char>(1 + Rn(255)));                  // any byte
    }
    return s;
}
static std::string RandWord(uint32_t maxLen, const char* alphabet, uint32_t count) {
    std::string s; uint32_t n = Rn(maxLen + 1);
    for (uint32_t i = 0; i < n; i++) s.push_back(alphabet[Rn(count)]);
    return s;
}

static int RunScript(int cases) {
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        std::string a = RandText(24);
        Hex("a", a);
        // decode every character
        printf(" dec");
        for (unsigned pos = 0, guard = 0; pos < a.size() && guard < 64; guard++) {
            unsigned used = 0; unsigned c = S_decode(a.c_str() + pos, &used);
            printf(" %x/%u", c, used); pos += used;
        }
        printf(" len=%d", S_len(a.c_str()));
        // encode
        { unsigned short c = static_cast<unsigned short>(Rn(4) ? Rn(0x900) : Rnd()); int lim = static_cast<int>(Rn(5)); char buf[8] = {0};
          int n = S_encode(c, lim, buf); printf(" enc %x lim%d ->%d:%02x%02x%02x", c, lim, n, static_cast<unsigned char>(buf[0]), static_cast<unsigned char>(buf[1]), static_cast<unsigned char>(buf[2])); }
        // utf8 -> wide -> utf8
        std::vector<unsigned short> w = S_u2w(a.c_str());
        printf(" wide=%u:", static_cast<unsigned>(w.size()));
        for (unsigned short c : w) printf("%x,", c);
        w.push_back(0);
        Hex("back", S_w2u(w.data()));
        { int start = static_cast<int>(Rn(10)), count = static_cast<int>(Rn(12));
          printf(" sub(%d,%d)", start, count); Hex("", S_sub(a.c_str(), start, count));
          printf(" off(%d)=%d", count, S_off(a.c_str(), count)); }
        Hex("trim", S_trim(a.c_str()));
        Hex("up", S_upper(a.c_str()));
        Hex("lo", S_lower(a.c_str()));
        Hex("chop0", S_chop(a.c_str(), 0));
        Hex("chopc", S_chop(a.c_str(), a.empty() || Rn(2) ? 'x' : a[a.size() - 1]));
        // numbers
        { std::string h = RandWord(10, "0123456789abcdefABCDEFgx-", 25); std::string d = (Rn(2) ? std::string("0x") : Rn(2) ? std::string("0X") : std::string()) + RandWord(9, "0123456789abcF- ", 16);
          printf(" xtoi(%s)=%d atoi(%s)=%d", h.c_str(), S_xtoi(h.c_str()), d.c_str(), S_atoi(d.c_str())); }
        // suffixes, identifiers
        { std::string t = RandWord(8, "abAB.", 5), s = Rn(3) ? RandWord(4, "abAB.", 5) : t.substr(t.size() - Rn(static_cast<uint32_t>(t.size()) + 1));
          printf(" ends(%s,%s)=%d/%d", t.c_str(), s.c_str(), S_ends(t.c_str(), s.c_str()), S_endsi(t.c_str(), s.c_str()));
          std::string i = RandWord(6, "aZ_9 .", Rn(4) ? 4u : 6u); printf(" ident(%s)=%d", i.c_str(), S_ident(i.c_str())); }
        // wildcards
        { std::string t = Rn(4) ? RandWord(10, "abc", 3) : RandText(8), p = RandWord(7, "abc*?", 5);
          Hex("wt", t); printf(" wild(%s)=%d", p.c_str(), S_wild(t.c_str(), p.c_str())); }
        // formatting, sometimes longer than the 256 byte first buffer and the 512 byte second one
        { std::string s = RandWord(Rn(5) ? 20u : 700u, "abc defXYZ", 10); int v = static_cast<int>(Rnd());
          static const char* const kF[] = {"%d|%s", "[%8d] %s!", "%x %s %%", "%u:%s:%c", "%s"};
          uint32_t f = Rn(5); std::string r = f == 4 ? S_printf(kF[4], 0, s.c_str(), true) : S_printf(kF[f], v, s.c_str(), false);
          printf(" fmt%u", f); Hex("", r); }
        // tokens
        { std::string t = RandWord(20, "ab,; c", 6), d = Rn(3) ? std::string(",;") : RandWord(2, ", a", 3);
          std::vector<std::string> v = S_tokens(t.c_str(), d.c_str());
          printf(" tok(%s|%s)=%u", t.c_str(), d.c_str(), static_cast<unsigned>(v.size()));
          for (const std::string& s : v) printf("[%s]", s.c_str());
          int ok = 0, at = 0; std::string one = S_token1(t.c_str(), d.c_str(), &ok, &at);
          printf(" first=%d@%d[%s]", ok, at, one.c_str()); }
        // replace
        { std::string t = RandWord(Rn(4) ? 12u : 40u, "abc", 3), f = RandWord(2, "abc", 3) + "abc"[Rn(3)], r = RandWord(Rn(4) ? 3u : 30u, "abXY", 4);
          int n = 0; std::string o = S_replace(t.c_str(), f.c_str(), r.c_str(), &n);
          printf(" repl(%s,%s,%s)=%d[%s]", t.c_str(), f.c_str(), r.c_str(), n, o.c_str()); }
        // word starts (texts under 16 bytes: see the note at STR_PrevWord)
        { static const char* const kBits[] = {"a", "b", " ", " ", "\n", "\t", "\r", "\xc3\xa9", "\xe2\x82\xac"};
          std::string t; for (uint32_t i = Rn(13); i > 0; i--) { const char* b = kBits[Rn(9)]; if (t.size() + 3 < 16) t += b; }
          int idx = static_cast<int>(Rn(16)); Hex("words", t); printf(" prev(%d)=%d next(%d)=%d", idx, S_prev(t.c_str(), idx), idx, S_next(t.c_str(), idx)); }
        if (id == 0) Hex("seps", S_seps());
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
