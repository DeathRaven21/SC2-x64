#pragma once
#include "MeshMaterial.h"
#include "SimVectorCount.h"

namespace Moho {
// On x86 the inner vector stores eight-byte shared pointers. The outer
// vector stores sixteen-byte vector headers. Take a copy before reserving
// because the source may be an element of the vector being extended.
inline void InsertMeshMaterial(MeshMaterialSet& set,std::size_t index,MeshMaterialPtr value) {
    if (index>set.size()) throw std::out_of_range("mesh material index");
    if (set.size()==set.capacity()) set.reserve(SimVectorAppendCapacity<8>(set.size()));
    set.insert(set.begin()+index,std::move(value));                            // 0x9e60e0
}

inline void InsertMeshMaterialSet(MeshMaterialSets& sets,std::size_t index,MeshMaterialSet value) {
    if (index>sets.size()) throw std::out_of_range("mesh material set index");
    SimVectorCount<8>(value.size());
    if (sets.size()==sets.capacity()) sets.reserve(SimVectorAppendCapacity<16>(sets.size()));
    sets.insert(sets.begin()+index,std::move(value));                          // 0x9e5180
}

inline void AssignMeshMaterialSet(MeshMaterialSet& dest,const MeshMaterialSet& source) {
    if (&dest==&source) return;
    SimVectorCount<8>(source.size());
    if (source.size()>dest.capacity()) MeshMaterialSet(source).swap(dest);
    else dest.assign(source.begin(),source.end());                             // 0x9e90f0
}
} // namespace Moho
