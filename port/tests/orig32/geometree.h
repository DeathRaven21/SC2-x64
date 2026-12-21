#pragma once
#include "frustum.h"
#include "../float_fixture.h"
#include <cstddef>

namespace geo32 {
using Index=unsigned;
struct Node {
    gpg::AxisAlignedBox box{};
    Index renderLeaf=0,collisionLeaf=0;
    Index minVertex=~0u,maxVertex=0,firstIndex=~0u,triangles=0;
    Node *left=nullptr,*right=nullptr;
};
struct Range { Index minVertex,maxVertex,firstIndex,endIndex; };
template<class T> struct Buffer {
    Index proxy=0;
    T *first=nullptr,*last=nullptr,*limit=nullptr;
    unsigned size() const { return first ? unsigned(last-first) : 0; }
};

struct Tree {
    Index renderThreshold=0,collisionThreshold=0;
    float maxDiagonal=0;
    Index baseVertex=0,baseIndex=0;
    const void* vertices=nullptr;
    Index stride=0;
    const Index* indices=nullptr;
    Node* root=nullptr;
    Buffer<Node*> traversal;
    Buffer<Index> ranks,recent;
    Index extra[3]{};
    gpg::Vector3 centroid{};

    Tree(Index render,Index collision,float diagonal) {
        Call(0x4901d0,{0,render,collision,0,0,0,floats::Bits(diagonal)},{P(this)});
    }
    Tree(const Tree&)=delete;
    ~Tree() { Call(0x490260,{},{P(this)}); }
    void Reset() { Call(0x490320,{0,0,0,0,P(this)}); }
    void Read(const std::uint8_t*& cursor) {
        root=reinterpret_cast<Node*>(Call(0xefe00e,{},{sizeof(Node)}));
        Call(0x493180,{0,P(this)},{P(&cursor),P(root)});
    }
    void RefreshRanges() { Call(0x490a80,{0,P(this)}); }
};
static_assert(sizeof(Node)==0x38 && sizeof(Tree)==0x6c && offsetof(Tree,root)==0x20);
} // namespace geo32
