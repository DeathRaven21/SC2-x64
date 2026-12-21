// Hierarchical search between the border nodes of a 4x4 child grid.
#include "gpg/HaStar.h"
#include "gpg/HaStarQueue.h"
#include <algorithm>
#include <unordered_map>

namespace gpg::HaStar {

// 0xb712e0. Visit every child sharing this point. Child order and node order
// determine the order of insertions when paths have equal costs.
void SubclusterData::Expand(Position point, float spent, std::vector<Successor>& out) const {
    const int x = X(point), y = Y(point), size = CellSize[level];
    const auto r = IndexWindow(level, x, y, 4, 4);
    for (int cy = r.y0; cy < r.y1; ++cy) {
        for (int cx = r.x0; cx < r.x1; ++cx) {
            const Cluster& child = children[4 * cy + cx];
            const int ox = cx * size, oy = cy * size;
            const int from = child.Find(Pack(x - ox, y - oy));
            if (from < 0) continue;
            for (unsigned j = 0; j < child.Size(); ++j) {
                if (!child.Connected(from, j)) continue;
                const float cost = child.Cost(from, j);
                Position p = child.Node(j);
                out.push_back({spent + cost, Pack(ox + X(p), oy + Y(p)), cost});
            }
        }
    }
}

// 0xb71530. The original reads the byte past CellSize for level 3 (zero).
void SubclusterData::Border(fastvector<Position>& out) const {
    out.ResetStorage();
    const int mask = (level == 3 ? 0 : CellSize[level + 1]) - 1;
    for (int i = 0; i < 16; ++i) {
        const Cluster& c = children[i];
        for (unsigned j = 0; j < c.Size(); ++j) {
            const Position p = c.Node(j);
            const int x = X(p) + (i % 4) * CellSize[level];
            const int y = Y(p) + (i / 4) * CellSize[level];
            if ((x & mask) && (y & mask)) continue;
            const Position global = Pack(x, y);
            if (out.mEnd == out.mCapacity) out.InsertRange(out.end(), &global, &global + 1);
            else *out.mEnd++ = global;
        }
    }
    std::sort(out.begin(), out.end());
    out.mEnd = std::unique(out.begin(), out.end());
}

namespace {
// 0xb71ad0. Hash order is not observed: lookups use packed coordinates and
// the open heap exclusively decides visitation order. The heuristic is zero.
struct Search {
    struct Node {
        enum { Unseen, Open, Closed } state = Unseen;
        Node* parent = nullptr;
        float cost = 0;
        Position point = 0;
        int handle = -1;
    };
    std::unordered_map<Position, Node> visited;
    OpenQueue<Node*> queue;
    std::vector<Successor> next;

    // 0xb73440, and the relaxation in 0xb734e0
    void Offer(Position p, float g, Node* parent) {
        auto& node = visited[p];
        if (node.state == Node::Closed || (node.state == Node::Open && node.cost <= g)) return;
        node.point = p;
        node.parent = parent;
        node.cost = g;
        if (node.state == Node::Unseen) {
            node.state = Node::Open;
            node.handle = queue.Push(g, &node);
        } else {
            queue.ChangeKey(node.handle, g);
        }
    }
    void Run(const SubclusterData& grid, Position start) {
        queue.Clear();
        visited.clear();
        Offer(start, 0, nullptr);
        while (!queue.Empty()) {
            Node* node = queue.Top().node;
            next.clear();
            grid.Expand(node->point, node->cost, next);
            node->state = Node::Closed;
            queue.Pop();
            for (const auto& s : next) Offer(s.point, s.total, node);
        }
    }
};
} // namespace

// 0xb716b0: only the lower triangle is needed, so the first source is node 1.
Cluster SubclusterData::Build() const {
    fastvector_n<Position,64> nodes;
    fastvector_n<int8_t,200> edges;
    Border(nodes);
    edges.resize(EdgeCount(static_cast<unsigned>(nodes.size())), -1);
    Search search;
    for (unsigned i = 1; i < nodes.size(); ++i) {
        search.Run(*this, nodes[i]);
        for (unsigned j = 0; j < i; ++j) {
            auto it = search.visited.find(nodes[j]);
            if (it != search.visited.end())
                edges[EdgeCount(i) + j] = EncodeCost(nodes[i], nodes[j], it->second.cost);
        }
    }
    Compact(nodes, edges);
    Cluster result;
    result.Assign(nodes.begin(), edges.begin(), static_cast<unsigned>(nodes.size()));
    return result;
}
} // namespace gpg::HaStar
