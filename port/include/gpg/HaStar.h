// Hierarchical pathfinding. Positions occupy two bytes in the original cluster
// payload: x first, then y. Packed values sort by y and then by x.
#pragma once
#include "gpg/Rect.h"
#include "gpg/fastvector.h"
#include <cstdint>
#include <vector>
#include <memory>

namespace gpg::HaStar {

using Position = uint16_t;
constexpr Position Pack(int x, int y) { return static_cast<Position>((x & 255) | ((y & 255) << 8)); }
constexpr int X(Position p) { return p & 255; }
constexpr int Y(Position p) { return p >> 8; }
constexpr unsigned EdgeCount(unsigned n) { return (n * (n - 1)) >> 1; }

inline constexpr int CellSize[] = {1, 8, 32, 128};  // 0x133d77c
inline constexpr int Shift[] = {0, 3, 5, 7};        // 0x133d780
Rect2i CellWindow(int level, int x, int y, int maxX, int maxY);
Rect2i IndexWindow(int level, int x, int y, int maxX, int maxY);

float Octile(float dx, float dy);
int8_t EncodeCost(Position a, Position b, float pathCost);
void Compact(fastvector<Position>& nodes, fastvector<int8_t>& edges);

// A handle shares its node and cost block. The owning cache holds only a
// non-owning pointer and must forget it before the final release frees the block.
class Cluster {
public:
    struct ICache {
        virtual unsigned Remove(const void* key) = 0;
    protected:
        ~ICache() = default;
    };
    struct Data {
        unsigned refs;
        ICache* cache;
        const void* key;
        uint8_t* Payload() { return reinterpret_cast<uint8_t*>(this + 1); }
    };
    Cluster() = default;
    explicit Cluster(Data* data);
    Cluster(const Cluster& c);
    Cluster& operator=(const Cluster& c);
    ~Cluster();
    void Assign(const Position* nodes, const int8_t* edges, unsigned n);
    Data* Get() const { return mData; }
    unsigned Size() const { return mData ? *mData->Payload() : 0; }
    int Compare(const Cluster& other) const;
    uint32_t Hash() const;
    Position Node(unsigned i) const;
    int Find(Position p) const;
    int8_t Code(unsigned i, unsigned j) const;
    bool Connected(unsigned i, unsigned j) const { return i != j && Code(i, j) >= 0; }
    float Distance(unsigned i, unsigned j) const;
    float Cost(unsigned i, unsigned j) const; // requires Connected(i,j)

private:
    void Release();
    Data* mData = nullptr;
};

// Nine rows of nine passability bits. The outermost cells overlap neighboring tiles.
struct OccupationData {
    uint16_t rows[9]{};
    uint32_t Hash() const;
    bool operator<(const OccupationData& other) const;
    bool Open(int x, int y) const { return (rows[y] & (1u << x)) != 0; }
    void Entrances(fastvector<Position>& out) const;
    void Costs(const fastvector<Position>& nodes, fastvector<int8_t>& edges) const;
    Cluster Build() const;
};

struct Successor {
    float total;
    Position point;
    float step;
};
struct SubclusterData {
    Cluster children[16];
    int level = 1; // child level
    uint32_t Hash() const;
    bool operator<(const SubclusterData& other) const;
    void Expand(Position point, float spent, std::vector<Successor>& out) const;
    void Border(fastvector<Position>& out) const;
    Cluster Build() const;
};

class ClusterCache {
public:
    ClusterCache();
    Cluster Get(const OccupationData& key) const;
    Cluster Get(const SubclusterData& key) const;
    size_t CellCount() const;
    size_t ParentCount() const;
private:
    struct Impl;
    std::shared_ptr<Impl> mImpl;
};

} // namespace gpg::HaStar
