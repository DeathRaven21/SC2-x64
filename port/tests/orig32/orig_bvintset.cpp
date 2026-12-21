// orig32_bvintset.exe: runs tests/bvintset_script.inc against the ORIGINAL Moho::BVIntSet code of the game exe.
// Each adapter function states the original address and the register convention recovered from the disassembly.
#include "orig32.h"
#include <cstdlib>
#include <cstring>

struct OSet {                    // the 32-bit object exactly as the exe lays it out (0x20 bytes)
    uint32_t first, pad;
    uint32_t *start, *end, *cap, *orig;
    uint32_t inl[2];
};
static_assert(sizeof(OSet) == 0x20, "this file must be built 32-bit");
typedef OSet Set;
struct OIter { OSet* set; uint32_t pos; };

static Set* Raw() { Set* s = static_cast<Set*>(malloc(sizeof(Set))); memset(s, 0xCD, sizeof(Set)); return s; }
static Set* A_new() { Set* s = Raw(); Regs r{}; r.ecx = P(s); Call(0x402ec0, r); return s; }                       // ctor: ecx = this
static Set* A_copy(const Set* o) { Set* s = Raw(); Regs r{}; r.ecx = P(s); Call(0x402dd0, r, {P(o)}); return s; }    // copy ctor: ecx = this, stack = &o
static void A_delete(Set* s) { Regs r{}; r.ecx = P(s); Call(0x402df0, r); free(s); }                               // reset storage: ecx = this
static unsigned A_first(const Set* s) { return s->first; }
static unsigned A_size(const Set* s) { return static_cast<unsigned>(s->end - s->start); }
static unsigned A_cap(const Set* s) { return static_cast<unsigned>(s->cap - s->start); }
static unsigned* A_words(Set* s) { return s->start; }
static void A_ensure(Set* s, unsigned lower, unsigned upper) { Regs r{}; r.eax = upper; Call(0x401630, r, {P(s), lower}); }
static void A_trim(Set* s) { Call(0x401560, Regs{}, {P(s)}); }
static int A_count(Set* s) { return static_cast<int>(Call(0x4012e0, Regs{}, {P(s)})); }
static unsigned A_next(Set* s, unsigned pos) { Regs r{}; r.eax = pos; r.edi = P(s); return Call(0x401460, r); }
static bool A_equals(Set* a, Set* b) { Regs r{}; r.eax = P(a); r.ecx = P(b); return (Call(0x401900, r) & 0xff) != 0; }
static Set* A_union(Set* a, Set* b) { Set* x = Raw(); Call(0x401960, Regs{}, {P(x), P(a), P(b)}); return x; }
static Set* A_xor(Set* a, Set* b) { Set* x = Raw(); Call(0x401aa0, Regs{}, {P(x), P(a), P(b)}); return x; }
static Set* A_intersection(Set* a, Set* b) { Set* x = Raw(); Call(0x401be0, Regs{}, {P(x), P(a), P(b)}); return x; }
static Set* A_difference(Set* a, Set* b) { Set* x = Raw(); Regs r{}; r.edx = P(a); r.esi = P(b); Call(0x401d60, r, {P(x)}); return x; }
static void A_addall(Set* dst, Set* src) { Regs r{}; r.eax = P(src); Call(0x401720, r, {P(dst)}); }
static void A_subtract(Set* a, Set* b) { Regs r{}; r.esi = P(a); Call(0x401760, r, {P(b)}); }
static void A_intersectwith(Set* a, Set* b) { Call(0x4017c0, Regs{}, {P(a), P(b)}); }
static unsigned A_erase(Set* s, unsigned first, unsigned last) {
    OIter f{s, first}, l{s, last}, out{nullptr, 0};
    Regs r{}; r.eax = P(&f); r.edx = P(&l); r.esi = P(s);
    Call(0x401220, r, {P(&out)});
    return out.pos;
}
static void A_addrange(Set* dst, Set* src, unsigned from, unsigned to) { Regs r{}; r.eax = P(dst); Call(0x402f30, r, {P(src), from, P(src), to}); }
struct OInsert { OSet* set; uint32_t pos; uint8_t fresh; };
static unsigned A_add(Set* s, unsigned id, bool* fresh) { OInsert out{nullptr, 0, 0}; Regs r{}; r.esi = id; r.edi = P(&out); Call(0x404650, r, {P(s)}); *fresh = out.fresh != 0; return out.pos; }
static bool A_remove(Set* s, unsigned id) { Regs r{}; r.eax = id; r.edx = P(s); return (Call(0x4046b0, r) & 1) != 0; }
static bool A_contains(Set* s, unsigned pos) { Regs r{}; r.ecx = pos; r.edx = P(s); return (Call(0x4045a0, r) & 1) != 0; }
static unsigned A_lower(Set* s, unsigned pos) { OIter out{nullptr, 0}; Regs r{}; r.eax = pos; r.ecx = P(s); r.esi = P(&out); Call(0x404560, r); return out.pos; }
static bool A_empty(Set* s) { Regs r{}; r.eax = P(s); return (Call(0x404730, r) & 0xff) != 0; }
// gpg::fastvector<unsigned> (the vector part starts at +8 of the set)
static void A_vinsert(Set* s, unsigned pos, const unsigned* vals, unsigned n) { Regs r{}; r.eax = P(&s->start); Call(0x402ac0, r, {P(s->start + pos), P(vals), P(vals + n)}); }
static void A_verase(Set* s, unsigned f, unsigned l) { Regs r{}; r.esi = P(s->start + f); r.edx = P(s->start + l); Call(0x402c60, r, {P(&s->start)}); }
static void A_vresize(Set* s, unsigned n, unsigned fill) { Regs r{}; r.esi = P(&s->start); Call(0x401e20, r, {n, P(&fill)}); }

#include "../bvintset_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 2000);
}
