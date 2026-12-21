// orig32_idpool.exe: runs tests/idpool_script.inc against the ORIGINAL Moho::IdPool code of the game exe.
#include "orig32.h"
#include <cstdlib>
#include <cstring>

struct OSet { uint32_t first, pad; uint32_t *start, *end, *cap, *orig; uint32_t inl[2]; };
struct OPool {                     // the 32-bit object exactly as the exe lays it out (0xcb0 bytes)
    uint32_t next, pad;
    OSet released;                 // +0x008
    OSet ring[100];                // +0x028
    int32_t head, tail;            // +0xca8, +0xcac
};
static_assert(sizeof(OSet) == 0x20 && sizeof(OPool) == 0xcb0, "this file must be built 32-bit");
typedef OPool Pool;
struct SetView;

static Pool* P_new() {
    Pool* p = static_cast<Pool*>(malloc(sizeof(Pool)));
    memset(p, 0xCD, sizeof(Pool));
    Call(0x4037b0, Regs{}, {P(p)});                                           // ctor: stack = this
    return p;
}
static void P_delete(Pool* p) { Regs r{}; r.esi = P(p); Call(0x403f30, r); free(p); }          // dtor: esi = this
static unsigned P_alloc(Pool* p) { Regs r{}; r.ecx = P(p); return Call(0x403850, r); }         // ecx = this
static void P_release(Pool* p, unsigned id) { Regs r{}; r.ecx = P(p); Call(0x403880, r, {id}); } // ecx = this, stack = id
static void P_update(Pool* p) { Call(0x4038c0, Regs{}, {P(p)}); }                             // stack = this
static unsigned P_next(Pool* p) { return p->next; }
static int P_head(Pool* p) { return p->head; }
static int P_tail(Pool* p) { return p->tail; }
static SetView P_released(Pool* p);
static SetView P_ring(Pool* p, int i);

#include "../idpool_script.inc"

static SetView View(OSet& s) { return SetView{s.first, static_cast<unsigned>(s.end - s.start), static_cast<unsigned>(s.cap - s.start), s.start}; }
static SetView P_released(Pool* p) { return View(p->released); }
static SetView P_ring(Pool* p, int i) { return View(p->ring[i]); }

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 300);
}
