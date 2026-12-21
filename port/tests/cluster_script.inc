#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

static unsigned rng = 0xb705f0;
static unsigned Pick(unsigned n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
static int RunScript(int count) {
    for (int t = 0; t < count; ++t) {
        const int x = int(Pick(521)) - 4, y = int(Pick(521)) - 4;
        const int w = Pick(520), h = Pick(520);
        auto a = Window(false, t & 3, x, y, w, h);
        auto b = Window(true, t & 3, x, y, w, h);
        printf("%d [%d %d %d %d] [%d %d %d %d]", t, a.x0, a.y0, a.x1, a.y1, b.x0, b.y0, b.x1, b.y1);
        uint16_t p = Pick(65536), q = Pick(65536);
        if (t % 71 == 0) q = p;
        const float dx = float(int(p & 255) - int(q & 255));
        const float dy = float(int(p >> 8) - int(q >> 8));
        float dist = Metric(dx, dy);
        float path = dist * std::exp(float(Pick(34)) / 6.0f);
        if (t % 3 == 1) path = std::nextafter(path, 0.0f);
        if (t % 3 == 2) path = std::nextafter(path, INFINITY);
        if (t % 7 == 0) path = float(int(Pick(100000)) - 500) / 10;
        printf(" %08x %d", Bits(dist), Encode(p, q, path));

        unsigned n = t % 101 == 0 ? 65 + Pick(60) : Pick(18);
        if (!t) n = 255;
        std::vector<uint16_t> nodes(n + 1);
        std::vector<int8_t> edges(n * (n - 1) / 2 + 1);
        for (unsigned i = 0; i < n; ++i) nodes[i] = Pick(65536);
        for (unsigned i = 0; i + 1 < edges.size(); ++i)
            edges[i] = t % 8 && Pick(8) < 3 ? static_cast<int8_t>(Pick(32)) : -1;
        Handle c;
        c.Assign(nodes.data(), edges.data(), n);
        printf(" %u %08x", c.Size(), c.Hash());
        auto* first = c.Get();
        c.Assign(nodes.data(), edges.data(), n);
        printf(" reuse%d", first == c.Get());
        {
            Handle other(c);
            printf(" shared%d cmp%d", other.Get() == c.Get(), c.Compare(other));
            if (n > 0) {
                unsigned i = Pick(n), j = Pick(n);
                printf(" find%d/%d", c.Find(nodes[i]), c.Find(q));
                printf(" edge%d/%08x", c.Connected(i, j), Bits(c.Distance(i, j)));
                if (c.Connected(i, j)) printf(" cost%08x", Bits(c.Cost(i, j)));
                if (t % 3 == 0) nodes[i] ^= 0x8080;
                if (t % 3 == 1 && n > 1) edges[0] ^= 1;
            }
            c.Assign(nodes.data(), edges.data(), n);
            printf(" distinct%d cmp%d/%d", other.Get() != c.Get(), c.Compare(other), other.Compare(c));
            n = Reduce(nodes.data(), edges.data(), n);
            c.Assign(nodes.data(), edges.data(), n);
            printf(" compact%u:%08x cmp%d", c.Size(), c.Hash(), c.Compare(other));
        }
        printf("\n");
    }
    return 0;
}
