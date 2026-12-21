// Differential test script for gpg::REnumType (exe 0xb5cd40 .. 0xb5ceb0) and the number parser 0xb632e0.
// ArchiveToken exercises registration and the fallback for values without names.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

static uint32_t g_rng = 0x0e9a11edu;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static const char* const kNames[] = {"None", "Air", "Land", "Sea", "LAND", "a", "A", "0x10", "12", "", "Orbital", "AirLand"};
static const char* const kPrefixes[] = {nullptr, "LAYER_", "e", "A", ""};
static std::string g_keep[4096]; static int g_kept = 0;

static int RunScript(int cases) {
    printf("type %s\n", E_token());
    for (int value : {-2147483647, -1, 0, 1, 2, 3, 4, 5, 2147483647}) {
        const auto name = E_lexical(value);
        int parsed = 0;
        int ok = E_set(name.c_str(), &parsed);
        printf("token %d %s %d %d\n", value, name.c_str(), ok, parsed);
    }
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        if (id % 40 == 0) {                                                // a new enum type
            const char* p = kPrefixes[Rn(5)]; E_new(p); printf(" new prefix=%s", p ? p : "<null>");
            for (uint32_t n = Rn(9); n > 0; n--) { const char* name = kNames[Rn(12)]; int v = Rn(3) ? static_cast<int>(1u << Rn(6)) : static_cast<int>(Rnd()); E_add(name, v); printf(" %s=%d", name, v); }
        }
        // a text made of names, prefixes, numbers and junk, joined with '|'
        std::string text;
        for (uint32_t parts = 1 + Rn(3), k = 0; k < parts; k++) {
            if (k) text += '|';
            if (Rn(4) == 0) text += kPrefixes[1 + Rn(4)];
            switch (Rn(5)) {
            case 0: case 1: { std::string n = kNames[Rn(12)]; if (Rn(3) == 0) for (char& c : n) c = static_cast<char>(c ^ (c >= 'A' && (c & 0xdf) <= 'Z' && Rn(2) ? 0x20 : 0)); text += n; } break;
            case 2: { static const char kA[] = "0123456789abcdefxA-g"; for (uint32_t n = Rn(7); n > 0; n--) text += kA[Rn(Rn(3) ? 10u : 20u)]; } break;
            case 3: text += Rn(2) ? "0x" : "0"; { static const char kA[] = "0123456789abcdef"; for (uint32_t n = Rn(6); n > 0; n--) text += kA[Rn(16)]; } break;
            default: break;
            }
        }
        int out = 0x5a5a5a5a; int ok = E_set(text.c_str(), &out);
        printf(" set(%s)=%d:%d", text.c_str(), ok, out);
        { const char* s = E_strip(text.c_str()); printf(" strip=%d", static_cast<int>(s - text.c_str())); }
        { const char* n = kNames[Rn(12)]; int v = -7; int f = E_value(n, &v); printf(" value(%s)=%d:%d", n, f, v);
          if (f) { std::string l = E_lexical(v); printf(" lex=[%s]", l.c_str()); } }
        { std::string num = text.substr(0, text.find('|')); int v = -9; unsigned cut = Rn(3) ? static_cast<unsigned>(num.size()) : Rn(static_cast<uint32_t>(num.size()) + 1);
          int f = E_parse(num.c_str(), cut, &v); printf(" parse(%s,%u)=%d:%d", num.c_str(), cut, f, v); }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
