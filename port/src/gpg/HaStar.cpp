#include "gpg/HaStar.h"
#include "gpg/Hash.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace gpg::HaStar {

// 0xb70770, 0xb707e0. A point on a boundary belongs to both sides.
Rect2i CellWindow(int level, int x, int y, int maxX, int maxY) {
    const int n = CellSize[level];
    return {std::max((x - 1) & -n, 0), std::max((y - 1) & -n, 0),
            std::min(((x + n) & -n) + 1, maxX), std::min(((y + n) & -n) + 1, maxY)};
}
Rect2i IndexWindow(int level, int x, int y, int maxX, int maxY) {
    const int s = Shift[level];
    return {std::max((x - 1) >> s, 0), std::max((y - 1) >> s, 0),
            std::min((x >> s) + 1, maxX), std::min((y >> s) + 1, maxY)};
}

// 0xb70e80. The constant at 0x13b6578 is the single-precision sqrt(2) minus one.
float Octile(float dx, float dy) {
    const float a = std::fabs(dx), b = std::fabs(dy);
    return b > a ? a * 0.41421353816986084f + b : b * 0.41421353816986084f + a;
}
static float DistanceBetween(Position a, Position b) {
    return Octile(static_cast<float>(X(a) - X(b)), static_cast<float>(Y(a) - Y(b)));
}

// 0xb70f00, 0xb71160. The original stores the scaled logarithm to a float
// before rounding upwards. Invalid x87 integer conversions end up clamped to 0.
int8_t EncodeCost(Position a, Position b, float pathCost) {
    const float distance = DistanceBetween(a, b);
    if (!(distance > 0 && pathCost > distance) || !std::isfinite(pathCost)) return 0;
    const float scaled = static_cast<float>(std::log(static_cast<double>(pathCost) / distance) * 6.0);
    return static_cast<int8_t>(std::min(std::ceil(scaled), 31.0f));
}

// Stored float constants, 0x13a67c8. Computing exp(k/6) at runtime changes several entries.
static constexpr float scale[] = {
    1.0f, 1.18136001f, 1.395612f, 1.64872098f, 1.947734f, 2.30097604f, 2.71828198f, 3.21127105f,
    3.79366803f, 4.48168898f, 5.29448986f, 6.25470114f, 7.38905621f, 8.72913837f, 10.3122587f, 12.1824942f,
    14.3919163f, 17.0020409f, 20.085537f, 23.7282581f, 28.0316257f, 33.1154518f, 39.1212845f, 46.2163353f,
    54.5981483f, 64.5000916f, 76.1978607f, 90.017128f, 106.342674f, 125.629028f, 148.413162f, 175.329437f
};

// 0xb70840. Remove isolated nodes, preserving both node order and triangular indexing.
void Compact(fastvector<Position>& nodes, fastvector<int8_t>& edges) {
    const auto count = static_cast<unsigned>(nodes.size());
    fastvector_n<uint8_t, 64> used;
    used.resize(count, 0);
    unsigned kept = 0;
    for (unsigned i = 1; i < count; ++i) {
        for (unsigned j = 0; j < i; ++j) {
            if (edges[EdgeCount(i) + j] < 0) continue;
            kept += !used[i] + !used[j];
            used[i] = used[j] = 1;
        }
    }
    if (kept == count) return;
    unsigned dst = 0, next = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (!used[i]) continue;
        for (unsigned j = 0; j < i; ++j)
            if (used[j]) edges[next++] = edges[EdgeCount(i) + j];
        nodes[dst++] = nodes[i];
    }
    nodes.mEnd = nodes.mStart + dst;
    edges.mEnd = edges.mStart + next;
}

// 0xb70fb0, 0xb70fd0, 0xb705a0
Cluster::Cluster(Data* data) : mData(data) { if (data) ++data->refs; }
Cluster::Cluster(const Cluster& c) : Cluster(c.mData) {}
Cluster& Cluster::operator=(const Cluster& c) {
    if (mData != c.mData) {
        Cluster hold(c);
        std::swap(hold.mData, mData);
    }
    return *this;
}
Cluster::~Cluster() { Release(); }
void Cluster::Release() {
    if (mData && --mData->refs == 0) {
        if (mData->cache) mData->cache->Remove(mData->key);
        mData->~Data();
        ::operator delete(mData);
    }
}

// 0xb705d0..0xb705e0. Pointer width changes the header but not the bytes being hashed.
static unsigned PayloadSize(unsigned n) { return 1 + 2 * n + EdgeCount(n); }

// 0xb706b0. Only a unique block with the same count can be reused.
void Cluster::Assign(const Position* nodes, const int8_t* edges, unsigned n) {
    if (n > 255) throw std::length_error("HaStar cluster exceeds byte node count");
    if (!mData || Size() != n || mData->refs != 1) {
        void* storage = ::operator new(sizeof(Data) + PayloadSize(n));
        auto* data = new (storage) Data{1, nullptr, nullptr};
        data->Payload()[0] = static_cast<uint8_t>(n);
        Release();
        mData = data;
    }
    auto* p = mData->Payload() + 1;
    if (n) std::memcpy(p, nodes, n * 2);
    if (n > 1) std::memcpy(p + 2 * n, edges, EdgeCount(n));
}

// 0xb705f0. Count participates as the first byte, even for unequal sizes.
int Cluster::Compare(const Cluster& other) const {
    if (mData == other.mData) return 0;
    if (!mData || !other.mData) return mData ? 1 : -1;
    int cmp = std::memcmp(mData->Payload(), other.mData->Payload(), PayloadSize(std::min(Size(), other.Size())));
    return (cmp > 0) - (cmp < 0);
}
uint32_t Cluster::Hash() const { // 0xb70690
    return mData ? HashBytes(mData->Payload(), PayloadSize(Size())) : 0;
}
Position Cluster::Node(unsigned i) const { // 0xb71010 / 0xb71020
    auto* p = mData->Payload() + 1 + 2 * i;
    return Pack(p[0], p[1]);
}
int Cluster::Find(Position p) const { // 0xb710c0
    for (unsigned i = 0; i < Size(); ++i) if (Node(i) == p) return static_cast<int>(i);
    return -1;
}
int8_t Cluster::Code(unsigned i, unsigned j) const { // 0xb71100, 0xb71220
    if (i == j) return -1;
    if (i < j) std::swap(i, j);
    return static_cast<int8_t>(mData->Payload()[1 + 2 * Size() + EdgeCount(i) + j]);
}
float Cluster::Distance(unsigned i, unsigned j) const { // 0xb71030
    return DistanceBetween(Node(i), Node(j));
}
float Cluster::Cost(unsigned i, unsigned j) const { // 0xb711d0
    const auto code = Code(i, j);
    if (static_cast<unsigned>(code) >= 32) throw std::out_of_range("HaStar edge has no cost");
    return Distance(i, j) * scale[code];
}
} // namespace gpg::HaStar
