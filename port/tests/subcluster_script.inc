// Whole parent build plus direct comparison of the ordered border and one
// neighbour expansion. The dense cases force the inline vectors to grow.
#include <cstdio>
#include <vector>
static unsigned seed = 0xb716b0;
static unsigned Pick(unsigned n) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed % n;
}
static int RunScript(int n) {
    for (int t = 0; t < n; ++t) {
        Grid grid{};
        grid.level = 1 + (t & 1);
        const unsigned width = grid.level == 1 ? 8 : 32;
        for (auto& child : grid.children) {
            std::vector<uint16_t> nodes;
            const bool dense = t % 127 == 4;
            unsigned stride = dense ? width / 4 : width / 2;
            for (unsigned y = 0; y <= width; y += stride)
                for (unsigned x = 0; x <= width; x += stride)
                    if ((!y || !x || x == width || y == width) && (dense || t == 1 || (t > 1 && Pick(5) < 3)))
                        nodes.push_back(static_cast<uint16_t>(x + 256 * y));
            unsigned size = static_cast<unsigned>(nodes.size());
            std::vector<int8_t> edges(size * (size - 1) / 2 + 1);
            for (auto& e : edges) e = t == 1 ? 0 : Pick(3) == 0 ? -1 : static_cast<int8_t>(Pick(12));
            if (!size) nodes.push_back(0);
            child.Assign(nodes.data(), edges.data(), size);
        }
        auto border = Border(grid);
        printf("%d B", t);
        for (auto p : border) printf(" %04x", p);
        unsigned point = t % 2 || border.empty() ? (Pick(5) + 256 * Pick(5)) * width : border[Pick(border.size())];
        printf(" N%04x", point);
        Neighbors(grid, static_cast<uint16_t>(point), float(Pick(1000)) / 8);
        printf(" R");
        DumpResult(grid);
        printf("\n");
    }
    return 0;
}
