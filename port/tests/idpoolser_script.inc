// A complete by-value object followed by another reference to the same
// type, a serializer body, an owned and a repeated pointer, or individual
// fields. Check the wire bytes and both pools after each operation.
#include "float_fixture.h"

namespace {
struct SetView { unsigned first, size; const unsigned* words; };
static SetView Released(Pool*);
static SetView Recent(Pool*, unsigned);
static void Load(FILE*, Pool*, unsigned);

static void Trace(Pool* p) {
    const SetView free = Released(p);
    std::printf("%08x %x %x %x %x ", NextId(p), Head(p), Tail(p), free.first, free.size);
    for (unsigned i = 0; i < free.size; ++i) floats::Print(free.words[i]);
    // Include empty periods and the position of each set in the ring.
    unsigned hash = 2166136261u;
    auto mix = [&](unsigned n) { hash = (hash ^ n) * 16777619u; };
    for (unsigned i = Head(p); i != Tail(p); i = (i + 1) % 100) {
        const SetView set = Recent(p, i);
        mix(i); mix(set.first); mix(set.size);
        for (unsigned j = 0; j < set.size; ++j) mix(set.words[j]);
    }
    floats::Print(hash);
}

static void Populate(Pool* pool, unsigned i, floats::Random& rng) {
    switch (i % 16) {
    case 0: // empty
        return;
    case 1: // empty ring, nonzero next
        ClearRing(pool); NextId(pool) = rng.Next() & 0xffff;
        return;
    case 2: // top of the id space spans both immediate and delayed returns
        NextId(pool) = 67;
        for (unsigned id = 0; id < 67; ++id) {
            if (id % 3) Release(pool, id);
            else AddFree(pool, id);
            if (id % 7 == 6) Update(pool);
        }
        return;
    case 3: // values above next are erased even if next never moved
        NextId(pool) = 32; AddFree(pool, 65); AddFree(pool, 30);
        Release(pool, 32); Release(pool, 130);
        return;
    case 4: { // signed comparison for next, unsigned word positions
        const unsigned n = 0x80000000u + rng.Next() % 512;
        NextId(pool) = n;
        Release(pool, n - 1); AddFree(pool, n - 2); AddFree(pool, n + 1);
        return;
    }
    case 5:
        NextId(pool) = 0x7fffffffu;
        Release(pool, 0x7ffffffeu); Release(pool, 0x7ffffffdu); AddFree(pool, 0x7fffff80u);
        return;
    case 6: // nonempty sets with next = 0
        Release(pool, 89); AddFree(pool, 2);
        return;
    case 7:
        NextId(pool) = 0xffffffffu;
        AddFree(pool, 51); Release(pool, 30);
        return;
    default:
        break;
    }

    const unsigned base = (i & 1) ? 0 : 30000 + rng.Next() % 100000;
    const unsigned count = 1 + rng.Next() % 1024;
    NextId(pool) = base + count;
    const unsigned periods = (i & 2) ? 98 + rng.Next() % 110 : rng.Next() % 15;
    for (unsigned j = 0; j < periods; ++j) {
        const unsigned id = base + rng.Next() % count;
        if (rng.Next() & 1) Release(pool, id);
        if ((rng.Next() & 3) == 0) AddFree(pool, id);
        Update(pool);
    }
    const unsigned n = NextId(pool);
    const unsigned high = 1 + rng.Next() % 50;
    for (unsigned j = 1; j <= high && j <= n; ++j) {
        Release(pool, n - j);
        if (rng.Next() & 1) AddFree(pool, n - j);
        if (j % 8 == 0) Update(pool);
    }
}

static int Run(unsigned count, const char* path) {
    Setup();
    FILE* file = std::fopen(path, "w+b");
    if (!file) return 2;
    floats::Random rng{0x4041f0};
    alignas(Pool) unsigned char a[sizeof(Pool)], b[sizeof(Pool)];
    for (unsigned i = 0; i < count; ++i) {
        const unsigned mode = (i + i / 16) % 6;
        const bool heapA = (i & 1) != 0, heapB = (i & 2) != 0;
        Pool* src = Make(a, heapA);
        Pool* dst = Make(b, heapB);
        std::printf("%u %u ", i, mode);
        Populate(src, i, rng);
        if ((i ^ (i / 16)) & 4) {
            NextId(dst) = 500;
            AddFree(dst, 2); AddFree(dst, 477);
            Release(dst, 311); Update(dst); Release(dst, 11);
        }
        Trace(src); Trace(dst);
        std::rewind(file);
        Save(file, src, mode);
        Trace(src);

        const long length = std::ftell(file);
        if (length <= 0) return 3;
        std::rewind(file);
        for (long j = 0; j < length; ++j) {
            const int ch = std::fgetc(file);
            if (ch == EOF) return 4;
            static const char hex[] = "0123456789abcdef";
            std::putchar(hex[ch >> 4]); std::putchar(hex[ch & 15]);
        }
        std::putchar(' ');
        std::rewind(file);
        Load(file, dst, mode);
        Trace(dst);
        if (std::ftell(file) != length) return 5;
        // Reuse the restored pool immediately, with the saved ring flattened.
        for (unsigned j = 0; j < 3; ++j) floats::Print(Allocate(dst));
        Drop(dst, heapB); Drop(src, heapA);
        std::putchar('\n');
    }
    std::fclose(file);
    return 0;
}
} // namespace
