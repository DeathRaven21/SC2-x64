#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Field { const char* name; uint32_t type; int offset, version; const char* desc; };
struct Archive { uint32_t* vt; uint32_t* cursor; };
static uint32_t types[2];
static uint32_t Word(uint32_t p, unsigned off) { return *reinterpret_cast<uint32_t*>(p + off); }
static Regs This(uint32_t p) { Regs r{}; r.ecx = p; return r; }
static uint32_t Slot(uint32_t p, unsigned i) { return Word(Word(p, 0), i * 4); }
static const char* Name(uint32_t p) { return reinterpret_cast<const char*>(Call(Slot(p, 3), This(p))); }
static int __cdecl NoExit(void*) { return 0; }
static void Metadata(int k) {
    auto t = types[k];
    printf("%s %d", Name(t), static_cast<int>(Word(t, 8)));
    for (auto* f = reinterpret_cast<Field*>(Word(t, 0x3c)); P(f) != Word(t, 0x40); ++f)
        printf(" %s:%s:%d:%d:%d", f->name, Name(f->type), f->offset, f->version, f->desc != nullptr);
    printf("\n");
}
static void __thiscall Store(Archive* a, uint32_t v) { *a->cursor++ = v; }
static void __thiscall Fetch(Archive* a, uint32_t* v) { *v = *a->cursor++; }
static void Save(int k, uint32_t* input, uint32_t* wire) {
    uint32_t vt[10]{};
    vt[k ? 3 : 9] = P((void*)Store);
    Archive a{vt, wire};
    Call(Word(types[k], 0x14), {}, {P(&a), P(input), 0, 0});
    if (a.cursor != wire + 4) abort();
}
static void Load(int k, uint32_t* input, uint32_t* loaded) {
    uint32_t vt[11]{};
    vt[k ? 4 : 10] = P((void*)Fetch);
    Archive a{vt, input};
    Call(Word(types[k], 0x1c), {}, {P(&a), P(loaded), 0, 0});
    if (a.cursor != input + 4) abort();
}
#include "../rect_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0xefdfec, (void*)NoExit);
    Call(0xb5d550); Call(0xb5e800);
    types[0] = Call(0xb6fe20);
    types[1] = Call(0xb700d0);
    for (auto ctor : {0xb703a0u, 0xb70300u}) {
        auto helper = Call(ctor);
        Call(Slot(helper, 0), This(helper));
    }
    int result = RunScript(argc > 1 ? atoi(argv[1]) : 20000);
    for (auto t : types) Call(Slot(t, 2), This(t), {0});
    return result;
}
