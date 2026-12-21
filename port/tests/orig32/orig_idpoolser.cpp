// Same cases against original IdPool metadata, construction, save and load.
#include "bvser.h"
#include "../idpoolser_watch.h"

namespace {
using namespace bvser32;
struct Bits { U first, unused; U *start, *end, *cap, *original; U small[2]; };
struct alignas(8) Pool { U next, pad; Bits released, ring[100]; U head, tail; };
static_assert(sizeof(Bits) == 0x20 && sizeof(Pool) == 0xcb0);
U poolType;

static void Check(bool ok) { if (!ok) std::abort(); }

void Destructors() {
    HookJump(0xbbc8a0, reinterpret_cast<void*>(&ObserveFree));
    U obj = 0;
    Call(0x4031e0, {0, P(&obj)});
    Check(obj == 0x131f4a4);
    obj = 0;
    Check(Call(0x4031c0, {0, P(&obj)}, {0}) == P(&obj) && obj == 0x131f4a4);
    void* storage = std::malloc(4);
    Watch(nullptr, nullptr, storage);
    Call(0x4031c0, {0, P(storage)}, {1});
    Check(frees == 3);
    Watch(nullptr, nullptr, nullptr);

    for (U f : {0x4032e0u, 0x403560u, 0x4035c0u, 0x403700u, 0x403760u}) {
        const bool deleting = f == 0x403560 || f == 0x403700;
        for (U flags = 0; flags <= unsigned(deleting); ++flags) {
            U* t = static_cast<U*>(std::malloc(0x64));
            Call(0xb5cb00, {0, P(t)});
            U field[5]{};
            Call(0x410bb0, {P(t + 10)}, {P(field)});
            Call(0x410bb0, {P(t + 14)}, {P(field)});
            Watch(reinterpret_cast<void*>(t[15]), reinterpret_cast<void*>(t[11]), t);
            if (deleting) Call(f, {0, P(t)}, {flags});
            else Call(f, {0, P(t), 0, 0, P(t)});
            Check(frees == (flags ? 123u : 12u));
            if (!flags) {
                Check(t[0] == 0x131f4a4 && !(t[11] | t[12] | t[13] | t[15] | t[16] | t[17]));
                std::free(t);
            }
            if (f == 0x403700) FinishWatch();
            else Watch(nullptr, nullptr, nullptr);
        }
    }
}

void TypeInfo(U t, U size) {
    U slots = 0;
    for (unsigned i = 0; i < 6; ++i) if (Word(t + 0x48 + 4 * i)) slots |= 1u << i;
    const U name = Call(Slot(t, 3), {0, t});
    std::printf("%s %d %d %d %x %d %d %d ", reinterpret_cast<const char*>(name), Word(t + 8) == size,
                static_cast<int>(Word(t + 12)), Call(0xb5c9c0, {}, {name}) == t, slots,
                (Word(t + 4) & 0xffff) == 0x101, Word(t + 0x1c) != 0, Word(t + 0x14) != 0);
}
Pool* Make(void* place, bool heap) {
    U ref[2]{};
    if (heap) Check(Call(0xb5cd20, {0, poolType, 0, 0, P(ref)}) == P(ref));
    else Check(Call(Word(poolType + 0x54), {}, {P(ref), P(place)}) == P(ref));
    Check(ref[1] == poolType && (heap ? ref[0] != 0 : ref[0] == P(place)));
    return reinterpret_cast<Pool*>(ref[0]);
}
void Drop(Pool* p, bool heap) { Call(Word(poolType + (heap ? 0x50 : 0x5c)), {}, {P(p)}); }

void Setup() {
    Redirect();
    Destructors();
    Register();
    const U counted = Call(0x4034e0);
    poolType = Call(0x403660);
    // Check that a removed helper can be linked again before initialization.
    Call(0x403c10);
    Call(0x403a60);
    Call(0x403a30);
    Call(0x403a90);
    Check(Call(0x403a30) == 0x18caefc);
    Check(Lookup(0x151cb84) == counted);
    Check(Call(0x403d40) == poolType && Lookup(0x151cc30) == poolType);
    TypeInfo(counted, 8);
    TypeInfo(poolType, sizeof(Pool));
    U installed[25]{}, split[25]{};
    Call(0x403bf0, {P(installed)});
    Call(0x403d20, {P(split)});
    Call(0x403d30, {P(split)});
    for (U i = 18; i < 24; ++i)
        Check(installed[i] == split[i] && installed[i] == Word(poolType + 4 * i));

    Call(0xb661b0);
    TypeInfo(poolType, sizeof(Pool));
    std::printf("%d\n", Make(nullptr, false) == nullptr);
    Drop(nullptr, true);
}

unsigned& NextId(Pool* p) { return p->next; }
unsigned Head(Pool* p) { return p->head; }
unsigned Tail(Pool* p) { return p->tail; }
void ClearRing(Pool* p) { Call(0x403cb0, {0, 0, 0, 0, 0, P(p->ring)}); }
void Update(Pool* p) { Call(0x4038c0, {}, {P(p)}); }
void Release(Pool* p, unsigned id) { Call(0x403880, {0, P(p)}, {id}); }
void AddFree(Pool* p, unsigned id) {
    U out[3];
    Call(0x404650, {0, 0, 0, 0, id, P(out)}, {P(&p->released)});
}
unsigned Allocate(Pool* p) { return Call(0x403850, {0, P(p)}); }

// These four virtual slots write identical bytes for the same bit pattern.
// Log which one was selected and then forward to the original method.
void __thiscall WriteUInt(U a, U v) { std::putchar('U'); Call(0xb5ba90, {0, a}, {v}); }
void __thiscall WriteInt(U a, U v) { std::putchar('I'); Call(0xb5ba70, {0, a}, {v}); }
void __thiscall ReadUInt(U a, U p) { std::putchar('u'); Call(0xb5b540, {0, a}, {p}); }
void __thiscall ReadInt(U a, U p) { std::putchar('i'); Call(0xb5b500, {0, a}, {p}); }

struct Slots {
    U& vptr;
    U original, table[18];
    Slots(U& vt, U slot, void* unsignedFn, void* signedFn) : vptr(vt), original(vt) {
        for (U i = 0; i < 18; ++i) table[i] = Word(vt + 4 * i);
        table[slot] = P(unsignedFn);
        table[slot + 1] = P(signedFn);
        vptr = P(table);
    }
    ~Slots() { vptr = original; }
};

void Save(FILE* file, Pool* p, unsigned mode) {
    Writer w(file);
    Slots slots(w.data[0], 8, reinterpret_cast<void*>(&WriteUInt), reinterpret_cast<void*>(&WriteInt));
    w.Write(poolType, p);
    if (!mode) w.Write(poolType, p);
    else if (mode <= 2) Call(mode == 1 ? 0x403f80 : 0x403fd0, {P(&w), P(p)});
    else if (mode == 3) {
        U ref[2];
        Call(0x403fe0, {}, {P(ref), P(p)});
        Call(0xb66e90, {0, 0, 0, 0, 0, P(&w)}, {P(ref), 2, 0});
        Call(0xb66e90, {0, 0, 0, 0, 0, P(&w)}, {P(ref), 1, 0});
    } else if (mode == 4) {
        Check(Call(0x404490, {0, P(&p->next), 0, 0, P(&w)}) == P(&w));
        Check(Call(0x4044a0, {0, 0, 0, 0, 0, P(&w)}, {P(&p->released), 0}) == P(&w));
    } else {
        Call(0x403650, {0, P(&w), P(&p->next)});
        Call(0x404510, {}, {P(&w), P(&p->released), 0});
    }
}
} // namespace

#include "../idpoolser_script.inc"

namespace {
SetView View(const Bits& s) { return {s.first, static_cast<unsigned>(s.end - s.start), s.start}; }
SetView Released(Pool* p) { return View(p->released); }
SetView Recent(Pool* p, unsigned i) { return View(p->ring[i]); }

void Load(FILE* file, Pool* p, unsigned mode) {
    Reader r(file);
    Slots slots(r.data[0], 9, reinterpret_cast<void*>(&ReadUInt), reinterpret_cast<void*>(&ReadInt));
    r.Read(poolType, p);
    Trace(p);
    if (!mode) r.Read(poolType, p);
    else if (mode <= 2) Call(mode == 1 ? 0x403f70 : 0x403fc0, {0, P(&r), P(p)});
    else if (mode == 3) {
        const U first = Call(0xb66610, {}, {P(&r), 0});
        const U again = Call(0xb66610, {}, {P(&r), 0});
        std::printf("%d %d %d ", first == again, Word(first + 4) == poolType, static_cast<int>(Word(first + 16)));
        Trace(reinterpret_cast<Pool*>(Word(first)));
    } else if (mode == 4) {
        Check(Call(0x404440, {0, P(&p->next), 0, 0, P(&r)}) == P(&r));
        Check(Call(0x404450, {P(&r)}, {P(&p->released), 0}) == P(&r));
    } else {
        Call(0x403640, {0, P(&r), P(&p->next)});
        Call(0x4044e0, {0, 0, 0, 0, P(&r)}, {P(&p->released), 0});
    }
}
} // namespace

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 4096, "idpoolser_orig.tmp");
}
