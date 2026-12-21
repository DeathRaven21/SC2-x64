// Differential test script for Moho::BVIntSet, compiled twice:
//   - into port64_bvintset.exe against the 64-bit port (tests/port_bvintset.cpp)
//   - into orig32.exe against the ORIGINAL machine code of the game exe (tests/orig32/…)
// Both print the same transcript when the port is exact; tests/run_diff.bat compares them byte for byte.
// The including file provides the adapter (type Set and the A_* functions listed in README.md).
#include <cstdio>
#include <cstdint>
#include <vector>

static uint32_t g_rng = 0x1234567u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static void Dump(const char* tag, Set* s) {
    // first word index, word count, capacity, then every non-zero word as index:value (the zero words are implied)
    printf("%s f=%u n=%u cap=%u w=", tag, A_first(s), A_size(s), A_cap(s));
    const unsigned* w = A_words(s);
    for (unsigned i = 0; i < A_size(s); i++) if (w[i]) printf(" %u:%08x", i, w[i]);
    printf("\n");
}

// A set built the way the engine builds them: reserve the word range, set bits, optionally trim.
// lowPad / highPad words of zeros are left around the members so Trim has work to do.
static Set* Build(const char* tag, bool trim) {
    Set* s = A_new();
    uint32_t kind = Rn(10);
    if (kind == 0) { Dump(tag, s); return s; }                         // empty
    uint32_t baseWord = kind < 4 ? Rn(4) : kind < 8 ? Rn(200) : 1000 + Rn(60000);
    uint32_t lowPad = Rn(3), span = 1 + Rn(kind < 6 ? 2 : 7), highPad = Rn(3);
    uint32_t lower = (baseWord) * 32 + Rn(32);
    uint32_t upper = (baseWord + lowPad + span + highPad) * 32 - Rn(32);
    if (upper <= lower) upper = lower + 1;
    A_ensure(s, lower, upper);
    uint32_t nbits = Rn(5) == 0 ? 0 : 1 + Rn(span * 12);
    unsigned* w = A_words(s);
    for (uint32_t i = 0; i < nbits; i++) {
        uint32_t bit = (baseWord + lowPad) * 32 + Rn(span * 32);
        uint32_t wi = (bit >> 5) - A_first(s);
        if (wi < A_size(s)) w[wi] |= 1u << (bit & 31);
    }
    if (trim) A_trim(s);
    Dump(tag, s);
    return s;
}

static void RunCase(int id) {
    printf("case %d\n", id);
    Set* a = Build("A", Rn(4) != 0);
    Set* b = Build("B", Rn(4) != 0);

    printf("count %d %d\n", A_count(a), A_count(b));
    // iterate A through GetNext (the engine's begin/++ loop), bounded
    {
        unsigned pos = A_next(a, 0xffffffffu), end = (A_size(a) + A_first(a)) * 32, n = 0;
        printf("iter");
        while (pos != end && n < 400) { printf(" %u", pos); pos = A_next(a, pos); n++; }
        printf(" | end %u\n", end);
        unsigned span = A_size(a) * 32 + 96, lo = A_first(a) * 32 > 40 ? A_first(a) * 32 - 40 : 0;
        printf("next");
        for (int k = 0; k < 6; k++) { unsigned p = lo + Rn(span); printf(" %u>%u", p, A_next(a, p)); }
        printf("\n");
    }
    printf("equals %d %d\n", (int)A_equals(a, b), (int)A_equals(b, a));
    { Set* c = A_copy(a); Dump("copy", c); printf("equals-copy %d\n", (int)A_equals(a, c)); A_delete(c); }

    { Set* r = A_union(a, b); Dump("union", r); A_delete(r); }
    { Set* r = A_xor(a, b); Dump("xor", r); A_delete(r); }
    { Set* r = A_intersection(a, b); Dump("and", r); A_delete(r); }
    { Set* r = A_difference(a, b); Dump("minus", r); A_delete(r); }
    { Set* r = A_difference(b, a); Dump("minus2", r); A_delete(r); }

    { Set* c = A_copy(a); A_addall(c, b); Dump("addall", c); A_delete(c); }
    { Set* c = A_copy(a); A_subtract(c, b); Dump("subtract", c); A_delete(c); }
    { Set* c = A_copy(a); A_intersectwith(c, b); Dump("intersectwith", c); A_delete(c); }
    { Set* c = A_copy(b); A_intersectwith(c, a); Dump("intersectwith2", c); A_delete(c); }

    // EraseRange: positions inside the stored word range
    if (A_size(a) != 0) {
        Set* c = A_copy(a);
        unsigned lo = A_first(c) * 32, hi = (A_size(c) + A_first(c)) * 32;
        unsigned first = lo + Rn(hi - lo), last = first + Rn(hi - first + 1);
        unsigned ret = A_erase(c, first, last);
        printf("erase %u %u -> %u ", first, last, ret); Dump("", c); A_delete(c);
    }
    // AddRange: a range inside B's stored words, added to a copy of A
    if (A_size(b) != 0) {
        Set* c = A_copy(a);
        unsigned lo = A_first(b) * 32, hi = (A_size(b) + A_first(b)) * 32;
        unsigned from = lo + Rn(hi - lo), to = from + Rn(hi - from + 1);
        A_addrange(c, b, from, to);
        printf("addrange %u %u ", from, to); Dump("", c); A_delete(c);
    }
    // EnsureBounds on a populated set
    {
        Set* c = A_copy(a);
        unsigned base = A_first(c) * 32, lower = base > 300 ? base - Rn(300) : Rn(200), upper = lower + Rn(600);
        A_ensure(c, lower, upper);
        printf("ensure %u %u ", lower, upper); Dump("", c);
        A_trim(c); Dump("ensure-trim", c); A_delete(c);
    }
    // single-member operations (their code sits in the IdPool part of the exe)
    {
        Set* c = A_copy(a);
        unsigned lo = A_first(c) * 32 > 70 ? A_first(c) * 32 - 70 : 0, span = A_size(c) * 32 + 140;
        for (int k = 0; k < 8; k++) {
            unsigned p = lo + Rn(span);
            switch (Rn(4)) {
            case 0: { bool fresh = false; unsigned at = A_add(c, p, &fresh); printf("add %u -> %u %d ", p, at, (int)fresh); Dump("", c); break; }
            case 1: { bool was = A_remove(c, p); printf("remove %u -> %d ", p, (int)was); Dump("", c); break; }
            case 2: printf("contains %u -> %d\n", p, (int)A_contains(c, p)); break;
            default: printf("lower %u -> %u\n", p, A_lower(c, p)); break;
            }
        }
        printf("empty %d %d\n", (int)A_empty(c), (int)A_empty(b));
        A_delete(c);
    }
    // the word vector's own operations called directly (InsertRange's growth rule is not reached through the set)
    {
        Set* c = A_copy(a);
        for (int k = 0; k < 4; k++) {
            unsigned n = A_size(c);
            switch (Rn(3)) {
            case 0: {
                unsigned pos = Rn(n + 1), cnt = Rn(7), vals[8];
                for (unsigned i = 0; i < cnt; i++) vals[i] = Rnd() | 1u;
                A_vinsert(c, pos, vals, cnt); printf("vinsert %u %u ", pos, cnt); Dump("", c); break; }
            case 1: {
                unsigned f = Rn(n + 1), l = f + Rn(n - f + 1);
                A_verase(c, f, l); printf("verase %u %u ", f, l); Dump("", c); break; }
            default: {
                unsigned m = Rn(n + 9), fill = Rnd();
                A_vresize(c, m, fill); printf("vresize %u %08x ", m, fill); Dump("", c); break; }
            }
        }
        A_delete(c);
    }
    A_delete(a); A_delete(b);
}

static int RunScript(int cases) {
    for (int i = 0; i < cases; i++) RunCase(i);
    printf("done %d cases\n", cases);
    return 0;
}
