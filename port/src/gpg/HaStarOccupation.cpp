#include "gpg/HaStar.h"
#include <algorithm>

namespace gpg::HaStar {

// 0xb75ff0. Scan the top, bottom, left, then right edges. A run containing
// the midpoint prefers it to a corner. Other runs round toward the midpoint.
void OccupationData::Entrances(fastvector<Position>& out) const {
    for (int edge = 0; edge < 4; ++edge) {
        const int boundary = (edge & 1) * 8;
        auto point = [&](int t) { return edge < 2 ? Pack(t, boundary) : Pack(boundary, t); };
        int first = -1;
        for (int t = 0; t <= 8; ++t) {
            const auto p = point(t);
            const bool pass = Open(X(p), Y(p));
            if (pass && first < 0) first = t;
            if (first < 0 || (pass && t < 8)) continue;
            const int last = pass ? t : t - 1;
            int mid;
            if (first <= 4 && last >= 4) mid = 4;
            else if (first == 0) mid = 0;
            else if (last == 8) mid = 8;
            else mid = (first + last + (last < 4)) >> 1;
            const auto entry = point(mid);
            out.InsertRange(out.end(), &entry, &entry + 1);
            first = -1;
        }
    }
    std::sort(out.begin(), out.end());
    out.mEnd = std::unique(out.begin(), out.end());
}

namespace {
// Per-cell intrusive FIFO, with a sentinel (0xb75fd0 / 0xb76870). A better
// distance to an already queued cell puts it at the back of the queue.
struct Cell {
    Cell *next = this, *prev = this;
    float cost = 0;
    bool reached = false;
    void Unlink() {
        next->prev = prev;
        prev->next = next;
        next = prev = this;
    }
    void Offer(Cell& queue, float distance) {
        if (reached && cost <= distance) return;
        reached = true;
        cost = distance;
        Unlink();
        next = queue.next;
        prev = &queue;
        queue.next = this;
        next->prev = this;
    }
};
}

// 0xb761e0. 0x13a6858..0x13a688f: the diagonal increment is 1.414f,
// deliberately different from the coefficient used for Octile.
void OccupationData::Costs(const fastvector<Position>& nodes, fastvector<int8_t>& edges) const {
    static constexpr int dx[] = {0, -1, 0, 1, -1, -1, 1, 1};
    static constexpr int dy[] = {-1, 0, 1, 0, -1, 1, 1, -1};
    static constexpr unsigned required[] = {0, 0, 0, 0, 3, 6, 12, 9};
    const unsigned n = static_cast<unsigned>(nodes.size());
    if (n < 2) { edges.ResetStorage(); return; }
    edges.resize(EdgeCount(n), -1);
    auto index = [](Position p) { return Y(p) * 9 + X(p); };
    for (unsigned i = 0; i + 1 < n; ++i) {
        Cell cells[81], queue;
        cells[index(nodes[i])].Offer(queue, 0);
        while (queue.prev != &queue) {
            Cell* current = queue.prev;
            current->Unlink();
            const int cell = static_cast<int>(current - cells);
            unsigned allowed = 0;
            for (int k = 0; k < 8; ++k) {
                if ((allowed & required[k]) != required[k]) continue;
                const int x = cell % 9 + dx[k], y = cell / 9 + dy[k];
                if (x < 0 || x > 8 || y < 0 || y > 8 || !Open(x,y)) continue;
                allowed |= 1u << k;
                cells[y * 9 + x].Offer(queue, current->cost + (k < 4 ? 1.0f : 1.414f));
            }
        }
        for (unsigned j = i + 1; j < n; ++j) {
            auto& end = cells[index(nodes[j])];
            edges[EdgeCount(j) + i] = end.reached ? EncodeCost(nodes[i], nodes[j], end.cost) : -1;
        }
    }
}

// 0xb768b0
Cluster OccupationData::Build() const {
    fastvector_n<Position,16> nodes;
    fastvector_n<int8_t,120> edges;
    Entrances(nodes);
    Costs(nodes, edges);
    Compact(nodes, edges);
    Cluster result;
    result.Assign(nodes.begin(), edges.begin(), static_cast<unsigned>(nodes.size()));
    return result;
}

} // namespace gpg::HaStar
