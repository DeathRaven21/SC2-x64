// Differential test script for the built-in gpg types (exe 0xb5cff0 .. 0xb5ee90, conversions 0xb5f460 .. and the
// integer parsers 0xb63400 ..). Types by index: 0 void, 1 char, 2 short, 3 int, 4 long, 5 signed char,
// 6 unsigned char, 7 unsigned short, 8 unsigned int, 9 unsigned long, 10 bool, 11 float, 12 string, 13 RType, 14 RObject.
// 15/16 mutable/const MemBuffer. The six integer lifecycle slots are invoked on both sides.
// The original uses its own sprintf, atof and string formatting routines.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

static uint32_t g_rng = 0x9e3779b9u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static int RunScript(int cases) {
    for (int k = 0; k < 17; k++) {
        printf("type %d name=[%s] funcs=%d bases=%d", k, B_name(k), B_funcs(k), B_nBases(k));
        if (k <= 11) printf(" size=%d", B_size(k));
        if (k >= 15) printf(" words=%d", B_size(k) / static_cast<int>(sizeof(void*)));
        printf("\n");
    }
    for (int k = 1; k <= 9; ++k) {
        const int size = B_size(k);
        for (uint32_t value : {0u, 1u, 0x80u, 0x8000u, 0x80000000u, 0x12345678u, 0xffffffffu}) {
            auto a = B_call(k, 0);
            auto wrapped = B_new(k);
            if (B_ptr(a)==B_ptr(wrapped)) std::abort();
            B_delete(wrapped);
            memcpy(B_ptr(a), &value, size);
            auto b = B_call(k, 1, nullptr, &a);
            uint32_t dst = 0xededededu;
            auto c = B_call(k, 3, &dst);
            printf("life %d %08x %d %08x", k, value, B_ptr(c) == &dst, dst);
            B_call(k, 5, &dst);
            auto d = B_call(k, 4, &dst, &b);
            printf(" %d %08x", B_ptr(d) == &dst, dst);
            B_call(k, 5, &dst);
            printf(" %08x %d %d\n", dst, B_ptr(a) != B_ptr(b), B_ptr(B_call(k, 4, nullptr, &b)) == nullptr);
            B_delete(b);
            B_delete(Ref{});
            B_call(k, 2, B_ptr(a));
        }
    }
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        int k = 1 + static_cast<int>(Rn(11));                            // char .. float
        std::string text;
        if (k == 10) { static const char* const kW[] = {"0", "1", "true", "FALSE", "Yes", "no", "False", "TRUE", "", "2", "nope", "yes ", "NO"}; text = kW[Rn(13)]; }
        else if (k == 11) { static const char kA[] = "0123456789.-e+ x"; for (uint32_t n = Rn(10); n > 0; n--) text += kA[Rn(Rn(4) ? 11u : 16u)]; }
        else {
            if (Rn(4) == 0) text += '-';
            if (Rn(3) == 0) text += Rn(2) ? "0x" : "0";
            static const char kA[] = "0123456789abcdefxA-gZ ";
            for (uint32_t n = Rn(12); n > 0; n--) text += kA[Rn(Rn(8) ? (Rn(2) ? 10u : 16u) : 22u)];
        }
        unsigned char out[8]; memset(out, 0xee, sizeof out);
        int ok = B_set(k, text.c_str(), out);
        printf(" set %d(%s)=%d:", k, text.c_str(), ok);
        for (unsigned char c : out) printf("%02x", c);
        unsigned char in[8]; for (unsigned char& c : in) c = static_cast<unsigned char>(Rnd());
        if (k == 11) { float f = static_cast<float>(static_cast<int>(Rn(2000001)) - 1000000) / static_cast<float>(1u << Rn(9)); memcpy(in, &f, 4); }
        printf(" get %02x%02x%02x%02x=[%s]", in[0], in[1], in[2], in[3], B_get(k, in).c_str());
        if (id % 16 == 0) { std::string s; for (uint32_t n = Rn(4) ? Rn(12) : Rn(60); n > 0; n--) s += static_cast<char>('a' + Rn(26)); printf(" str=[%s]", B_string(s.c_str()).c_str()); }
        if (id % 64 == 0) { unsigned char dummy[8] = {0}; printf(" void/RType lex=[%s][%s] set=%d", B_get(0, dummy).substr(0, 10).c_str(), B_get(13, dummy).substr(0, 11).c_str(), B_set(14, "1", dummy)); }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
