#include "cluster_fixture.h"
#include <cstdio>
#include <vector>

struct Grid { Handle children[16]; int level; };
struct Step { float total; uint16_t point, pad; float step; };
static std::vector<uint16_t> Border(const Grid& grid) {
    uint16_t buf[64];
    Vec<uint16_t> out{buf, buf, buf + 64, buf};
    Call(0xb71530, {}, {P(&grid), P(&out)});
    std::vector<uint16_t> result(out.start, out.end);
    if (out.start != buf) free(out.start);
    return result;
}
static void Neighbors(const Grid& grid, uint16_t p, float spent) {
    struct { uint32_t proxy; Step *begin, *end, *cap; } v{};
    Step desc{spent, p, 0, 0};
    auto* ctx = &grid;
    if (Call(0xb712e0, {}, {P(&ctx), P(&desc), P(&v)}) & 0xff) abort();
    for (auto* i = v.begin; i != v.end; ++i)
        printf(" %04x:%08x:%08x", i->point, Bits(i->step), Bits(i->total));
    free(v.begin);
}
static void DumpResult(const Grid& grid) {
    Handle c;
    Call(0xb716b0, {0, P(&grid)}, {P(&c)});
    unsigned n = c.Size(), len = 1 + 2 * n + n * (n - 1) / 2;
    for (unsigned j = 0; j < len; ++j) printf("%02x", c.Get()[12+j]);
}
#include "../subcluster_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 1000);
}
