#pragma once
#include "SimVectorCount.h"
#include "gpg/Geometry.h"
#include <cstdint>
#include <type_traits>
#include <vector>

namespace Moho::draw {
// The projection pass keeps one uncompressed vertex per distinct input
// index until the final diffuse or normal layout is known.
struct ProjectedDecalVertex {
    gpg::Vector3 position;
    gpg::Vector3 coordinates;
    std::uint32_t reserved[4];
    float frame[9];
};
static_assert(sizeof(ProjectedDecalVertex)==0x4c && std::is_trivially_copyable_v<ProjectedDecalVertex>);
using ProjectedDecalVertices=std::vector<ProjectedDecalVertex>;

inline void ReserveDecalVertices(ProjectedDecalVertices& v,std::size_t count) { // 0x9d1990
    v.reserve(SimVectorCount<0x4c>(count));                                    // 0x9d2340
}

inline ProjectedDecalVertex* InsertDecalVertex(ProjectedDecalVertices& v,std::size_t at,
                                               const ProjectedDecalVertex& source) { // 0x9d2220
    if (at>v.size()) throw std::out_of_range("decal vertex index");
    // Source can name an element moved by reserve or by suffix shifting.
    const auto value=source;                                                  // 0x9d2a80
    if (v.size()==v.capacity()) v.reserve(SimVectorAppendCapacity<0x4c>(v.size()));
    return &*v.insert(v.begin()+at,value);
}

inline void AppendDecalVertex(ProjectedDecalVertices& v,const ProjectedDecalVertex& source) {
    if (v.size()==v.capacity()) InsertDecalVertex(v,v.size(),source);           // 0x9d1ad0
    else v.push_back(source);
}
} // namespace Moho::draw
