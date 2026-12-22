#pragma once
#include "GroundDecalMesh.h"
#include "SimVectorCount.h"
#include <map>
#include <memory>
#include <utility>

namespace gpg::gal { class IndexBuffer; class VertexBuffer; }
namespace Moho {
struct ID3DTextureSheet;
namespace draw {

// The live pass owns the projected items and their bounds tree. Copies
// of the original detached material record carry only borrowed pointers.
template<class Item,class Tree> struct GroundDecalMaterial {                   // 0x9cfc60
    std::shared_ptr<ID3DTextureSheet> sheets[2];
    std::shared_ptr<gpg::gal::IndexBuffer> ib;
    std::shared_ptr<gpg::gal::VertexBuffer> vb;
    unsigned indices=0,vertices=0;
    Tree tree{};
    std::vector<Item> items;                                                   // 0x9d14b0
    bool dirty=false,visible=false;

    // Copy or move the pointer before reserving. The caller can pass a
    // reference into this same array. Original slots were four bytes.
    void Insert(std::size_t at,Item item) {                                    // 0x9d2460
        if (at>items.size()) throw std::out_of_range("decal item index");
        if (items.size()==items.capacity()) items.reserve(SimVectorAppendCapacity<4>(items.size()));
        items.insert(items.begin()+at,std::move(item));
    }
};

inline void CheckGroundMaterialCount(std::size_t size) {                        // 0x9d1eb0
    // The x86 map tests the 76-byte key/value pair limit less one.
    if (size>=0x35e50d6u) throw std::length_error("map/set<T> too long");
}

template<class T,class... Args>
auto InsertGroundMaterial(std::map<GroundDecalKey,T>& groups,
                          const GroundDecalKey& key,Args&&... args) {          // 0x9d1730
    const auto it=groups.lower_bound(key);                                     // 0x9d27f0
    if (it!=groups.end() && !(key<it->first)) return std::make_pair(it,false);
    CheckGroundMaterialCount(groups.size());
    return std::make_pair(groups.try_emplace(it,key,std::forward<Args>(args)...),true);
}
} // namespace draw
} // namespace Moho
