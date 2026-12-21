// port64_bvintset.exe: runs tests/bvintset_script.inc against the 64-bit port of Moho::BVIntSet.
// Its transcript must equal the one orig32.exe produces from the original game code.
#include "../src/moho/BVIntSet.h"
#include <cstdlib>
#include <new>

using Moho::BVIntSet;
typedef BVIntSet Set;

static Set* Raw() { return static_cast<Set*>(::operator new(sizeof(Set))); }
static Set* A_new() { return new (Raw()) BVIntSet(); }
static Set* A_copy(const Set* s) { return new (Raw()) BVIntSet(*s); }
static void A_delete(Set* s) { s->~BVIntSet(); ::operator delete(s); }
static unsigned A_first(const Set* s) { return s->mFirstWord; }
static unsigned A_size(const Set* s) { return static_cast<unsigned>(s->mWords.size()); }
static unsigned A_cap(const Set* s) { return static_cast<unsigned>(s->mWords.capacity()); }
static unsigned* A_words(Set* s) { return s->mWords.mStart; }
static void A_ensure(Set* s, unsigned lower, unsigned upper) { s->EnsureBounds(lower, upper); }
static void A_trim(Set* s) { s->Trim(); }
static int A_count(Set* s) { return s->Count(); }
static unsigned A_next(Set* s, unsigned pos) { return s->GetNext(pos); }
static bool A_equals(Set* a, Set* b) { return a->Equals(*b); }
static Set* A_union(Set* a, Set* b) { Set* r = Raw(); BVIntSet::Union(r, *a, *b); return r; }
static Set* A_xor(Set* a, Set* b) { Set* r = Raw(); BVIntSet::SymmetricDifference(r, *a, *b); return r; }
static Set* A_intersection(Set* a, Set* b) { Set* r = Raw(); BVIntSet::Intersection(r, *a, *b); return r; }
static Set* A_difference(Set* a, Set* b) { Set* r = Raw(); BVIntSet::Difference(r, *a, *b); return r; }
static void A_addall(Set* dst, Set* src) { dst->AddAll(*src); }
static void A_subtract(Set* a, Set* b) { a->Subtract(*b); }
static void A_intersectwith(Set* a, Set* b) { a->IntersectWith(*b); }
static unsigned A_erase(Set* s, unsigned first, unsigned last) {
    BVIntSet::Iterator f{s, first}, l{s, last};
    return s->EraseRange(f, l).mPos;
}
static void A_addrange(Set* dst, Set* src, unsigned from, unsigned to) { dst->AddRange(*src, from, to); }
static unsigned A_add(Set* s, unsigned id, bool* fresh) { BVIntSet::InsertResult r = s->Add(id); *fresh = r.mInserted; return r.mIt.mPos; }
static bool A_remove(Set* s, unsigned id) { return s->Remove(id); }
static bool A_contains(Set* s, unsigned pos) { return s->Contains(pos); }
static unsigned A_lower(Set* s, unsigned pos) { return s->LowerBound(pos).mPos; }
static bool A_empty(Set* s) { return s->empty(); }
static void A_vinsert(Set* s, unsigned pos, const unsigned* vals, unsigned n) { s->mWords.InsertRange(s->mWords.mStart + pos, vals, vals + n); }
static void A_verase(Set* s, unsigned f, unsigned l) { s->mWords.EraseRange(s->mWords.mStart + f, s->mWords.mStart + l); }
static void A_vresize(Set* s, unsigned n, unsigned fill) { s->mWords.resize(n, fill); }

#include "bvintset_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 2000); }
