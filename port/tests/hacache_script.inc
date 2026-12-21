#include <cstdio>
#include <cstdlib>
static uint32_t rng = 0xb76b90;
static unsigned Pick(unsigned n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
static int RunScript(int n) {
    Handle retained;
    for (int round = 0; round < n; ++round) {
        {
            Cache cache;
            Block blocks[56]{};
            Handle leaves[56];
            for (int i = 0; i < 56; ++i) {
                for (auto& row : blocks[i].rows) row = Pick(512);
                if (i == 1) blocks[i] = blocks[0];
                if (i == 2 || i == 3) {
                    for (auto& row : blocks[i].rows) row = i == 2 ? 0 : 0x8000;
                }
                auto& b = blocks[i];
                leaves[i] = cache.Get(b);
                auto extra = cache.Get(b);
                printf("C%08x %d%d %08x %d %u\n", b.Hash(), b < blocks[0], blocks[0] < b, leaves[i].Hash(),
                       extra.Get() == leaves[i].Get(), unsigned(cache.CellCount()));
            }
            Handle parents[40];
            Grid prev{};
            for (int i = 0; i < 40; ++i) {
                Grid g{};
                g.level = 1;
                for (auto& c : g.children) c = leaves[Pick(56)];
                if (i == 1) {
                    g = prev;
                    g.children[0] = leaves[3]; // same packed contents as leaf 2
                }
                if (i == 0) g.children[0] = leaves[2];
                parents[i] = cache.Get(g);
                auto extra = cache.Get(g);
                printf("P%08x %d%d %08x %d %d %u\n", g.Hash(), i && g < prev, i && prev < g,
                       parents[i].Hash(), extra.Get() == parents[i].Get(),
                       parents[0].Get() == parents[i].Get(), unsigned(cache.ParentCount()));
                prev = g;
            }
            Grid top{};
            top.level = 2;
            for (auto& child : top.children) child = parents[Pick(40)];
            retained = cache.Get(top);
            printf("T%08x %d %u %u\n", retained.Hash(), Owned(retained),
                   unsigned(cache.CellCount()), unsigned(cache.ParentCount()));
            for (auto& p : parents) p = Handle{};
            for (auto& c : leaves) c = Handle{};
            prev = Grid{};
            top = Grid{};
            printf("held %u %u\n", unsigned(cache.CellCount()), unsigned(cache.ParentCount()));
            if (round & 1) {
                retained = Handle{};
                printf("released %u %u\n", unsigned(cache.CellCount()), unsigned(cache.ParentCount()));
                retained = cache.Get(blocks[0]);
            }
        }
        printf("after %08x %d\n", retained.Hash(), Owned(retained));
    }
    return 0;
}
