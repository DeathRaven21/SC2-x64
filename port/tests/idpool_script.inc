// Differential test script for Moho::IdPool (and through it the ring buffer and BVIntSet::Add / Remove / LowerBound).
// Compiled twice, like bvintset_script.inc: against the 64-bit port and against the original code of the exe.
// The including file provides: type Pool; P_new, P_delete, P_alloc, P_release, P_update; and the state views
// P_next, P_head, P_tail, P_released, P_ring (a SetView of the pool's reusable set / of ring slot i).
#include <cstdio>
#include <cstdint>
#include <vector>

struct SetView { unsigned first, n, cap; const unsigned* w; };

static uint32_t g_rng = 0x9e3779b9u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static uint32_t Mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t MixSet(uint32_t h, SetView s) {
    h = Mix(Mix(Mix(h, s.first), s.n), s.cap);
    for (unsigned i = 0; i < s.n; i++) h = Mix(h, s.w[i]);
    return h;
}
// Everything observable in the pool: next id, reusable set, ring indices and every live ring set.
static uint32_t StateHash(Pool* p) {
    uint32_t h = Mix(2166136261u, P_next(p));
    h = MixSet(h, P_released(p));
    h = Mix(Mix(h, static_cast<uint32_t>(P_head(p))), static_cast<uint32_t>(P_tail(p)));
    for (int i = P_head(p); i != P_tail(p); i = (i + 1) % 100) h = MixSet(h, P_ring(p, i));
    return h;
}
static void DumpSet(const char* tag, int idx, SetView s) {
    printf("%s%d f=%u n=%u cap=%u w=", tag, idx, s.first, s.n, s.cap);
    for (unsigned i = 0; i < s.n; i++) if (s.w[i]) printf(" %u:%08x", i, s.w[i]);
    printf("\n");
}
static void DumpPool(Pool* p) {
    printf("pool next=%u head=%d tail=%d\n", P_next(p), P_head(p), P_tail(p));
    DumpSet("released", 0, P_released(p));
    for (int i = P_head(p); i != P_tail(p); i = (i + 1) % 100) { SetView s = P_ring(p, i); if (s.n) DumpSet("ring", i, s); }
}

static void RunCase(int id) {
    Pool* p = P_new();
    std::vector<unsigned> live;
    // per-case mix: how often ids are taken, given back, and how often a period ends
    uint32_t wAlloc = 2 + Rn(8), wRelease = 1 + Rn(8), wUpdate = 1 + Rn(id % 3 == 0 ? 2 : 12);
    uint32_t total = wAlloc + wRelease + wUpdate;
    uint32_t steps = 200 + Rn(id % 7 == 0 ? 6000 : 1200);
    bool odd = Rn(4) == 0;                       // this case also releases ids that are not live
    printf("case %d mix %u/%u/%u steps %u odd %d\n", id, wAlloc, wRelease, wUpdate, steps, (int)odd);
    DumpPool(p);
    for (uint32_t s = 0; s < steps; s++) {
        uint32_t r = Rn(total);
        if (r < wAlloc) {
            unsigned got = P_alloc(p);
            live.push_back(got);
            printf("a%u ", got);
        } else if (r < wAlloc + wRelease) {
            if (odd && Rn(25) == 0) {
                unsigned x = Rn(P_next(p) + 200);      // may be free already, never handed out, or beyond the pool
                P_release(p, x);
                printf("x%u ", x);
            } else if (!live.empty()) {
                size_t k = Rn(static_cast<uint32_t>(live.size()));
                unsigned x = live[k];
                live[k] = live.back(); live.pop_back();
                P_release(p, x);
                printf("r%u ", x);
            }
        } else {
            P_update(p);
            printf("u ");
        }
        if ((s & 15) == 15) printf("| %08x\n", StateHash(p));
    }
    printf("| %08x\n", StateHash(p));
    DumpPool(p);
    // drain: enough periods for every released id to come back, then take them all again
    for (int k = 0; k < 230; k++) P_update(p);
    printf("drained %08x next=%u\n", StateHash(p), P_next(p));
    for (int k = 0; k < 40; k++) printf("a%u ", P_alloc(p));
    printf("| %08x\n", StateHash(p));
    P_delete(p);
}

static int RunScript(int cases) {
    for (int i = 0; i < cases; i++) RunCase(i);
    printf("done %d cases\n", cases);
    return 0;
}
