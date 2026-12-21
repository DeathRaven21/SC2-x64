#pragma once
#include "Geometree.h"
#include "MapSection.h"
#include <cstring>
#include <unordered_set>

// Terrain and packed decals use the same relocated tree and section-one buffers.
namespace Moho::mapgeometry {
using Tree=draw::Geometree;
using U=std::uint32_t;
using Byte=std::uint8_t;

template<class T> T LoadValue(const Byte* p) {
    T value;
    std::memcpy(&value,p,sizeof value);
    return value;
}

template<class T>
bool MeshBuffer(const gpg::Bdf& bdf,unsigned offset,std::vector<T>& out) {
    auto size=bdf.Size(1);
    auto n=LoadValue<U>(bdf.Data(1)+offset);
    auto* data=bdf.Resolve(1,offset+4);
    auto pos=std::uintptr_t(data)-std::uintptr_t(bdf.Data(1));
    if (!data || !n || pos>=size || n>(size-pos)/sizeof(T)) return false;
    out.resize(n);
    std::memcpy(out.data(),data,n*sizeof(T));
    return true;
}

struct Nodes {
    const MapSection& section;
    std::unordered_set<unsigned> used;

    bool Read(const Byte* slot,std::unique_ptr<Tree::Node>& owner,const Tree::Mesh& mesh,unsigned depth=0) {
        if (section.Read(slot)==~0u) return true;
        auto* p=section.Array(slot,1,56);
        if (!p || depth>=128 || !used.insert(unsigned(p-section.base)).second) return false;
        auto node=std::make_unique<Tree::Node>();
        node->box.low=LoadValue<gpg::Vector3>(p);
        node->box.high=LoadValue<gpg::Vector3>(p+12);
        node->renderLeaf=section.Read(p+24);
        node->collisionLeaf=section.Read(p+28);
        node->minVertex=section.Read(p+32);
        node->maxVertex=section.Read(p+36);
        node->firstIndex=section.Read(p+40);
        node->triangles=section.Read(p+44);
        // Some shipped chunks store the vertex count as the upper bound.
        // Validate the referenced indices separately before submitting them.
        auto capacity=mesh.indexCount-mesh.baseIndex;
        if (node->minVertex>node->maxVertex || node->maxVertex>mesh.vertexCount-mesh.baseVertex ||
            node->firstIndex>capacity || node->triangles>(capacity-node->firstIndex)/3) return false;
        if (!Read(p+48,node->left,mesh,depth+1) || !Read(p+52,node->right,mesh,depth+1)) return false;
        for (const auto* child:{node->left.get(),node->right.get()}) {
            if (!child) continue;
            auto end=node->firstIndex+3ull*node->triangles;
            if (child->firstIndex<node->firstIndex || child->firstIndex+3ull*child->triangles>end) return false;
        }
        owner=std::move(node);
        return true;
    }
};
} // namespace Moho::mapgeometry
