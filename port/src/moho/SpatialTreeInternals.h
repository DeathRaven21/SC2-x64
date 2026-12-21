#pragma once
#include "SpatialTree.h"
#include "gpg/Rect.h"
#include <array>
#include <cfloat>

namespace Moho::spatial {

constexpr gpg::AxisAlignedBox Empty{{FLT_MAX,FLT_MAX,FLT_MAX},{-FLT_MAX,-FLT_MAX,-FLT_MAX}};
constexpr unsigned Layers[]={0x100,0x400,0x200,0x800};
struct Node;
struct Item {
    gpg::AxisAlignedBox bounds;
    unsigned flags;
    float order;
    void* object;
    SpatialTreeEntry* entry;
};

struct Bucket {
    Node* parent=nullptr;
    int changes=0;
    gpg::AxisAlignedBox bounds=Empty;
    std::list<Item> lists[4];
    unsigned mask=0;

    ~Bucket();                                                                // 0x5325a0
    bool EmptyFor(unsigned flags) const { return flags ? !(flags&mask) : !mask; }
    void Expand(const gpg::AxisAlignedBox&);                                   // 0x532010
    void Refit();                                                              // 0x533160
    void Refresh() { if (changes>500) Refit(); }                               // 0x531ff0
};

struct Node {
    Node* parent=nullptr;
    gpg::Rect2i rect{};
    int level=0;
    int counts[4]{};
    gpg::AxisAlignedBox bounds=Empty;
    std::unique_ptr<Node[]> children;
    std::unique_ptr<Bucket[]> cells;
    void Build(Node*,int,gpg::Rect2i);                                        // 0x5320b0
    bool EmptyFor(unsigned flags) const;                                        // 0x5323b0
    Bucket& Cell(float x,float z);                                             // 0x5348b0
    void Expand(const gpg::AxisAlignedBox&);                                   // 0x532420
    void Count(int layer,int delta);                                           // 0x5324c0, 0x532510
    void Refit();                                                              // 0x534810
};

struct Storage {
    std::array<std::unique_ptr<Node>,16> roots;
    Bucket outside;
    int width=0,height=0,cols=0,rows=0,depth=0;
    std::list<Item> pending;
    ~Storage();
    Bucket& Locate(gpg::Vector3 low);                                          // 0x532dd0
};

} // namespace Moho::spatial
