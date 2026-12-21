#pragma once
#include "DrawBounds.h"
#include "TerrainMesh.h"
#include <array>

namespace Moho {
struct SDecalInfo;
namespace draw {

struct GroundDecalKey {
    unsigned order=0,diffuse=0,normal=0;
    bool operator<(const GroundDecalKey& b) const;                            // 0x9cf0a0
};

struct GroundDecalMesh {
    // Both layouts start with world position, expiration in seconds, and
    // three half-precision projection coordinates. The normal layout packs
    // the nine coefficients of the tangent frame into the remaining halves.
    struct Vertex {
        gpg::Vector3 position;
        float expires;
        std::uint16_t packed[4];
    };
    struct NormalVertex {
        Vertex base;
        std::uint16_t frame[8];
    };
    static_assert(sizeof(Vertex)==24 && sizeof(NormalVertex)==40);

    GroundDecalKey key;
    Box3f box{};
    std::vector<std::uint16_t> indices;
    std::vector<std::uint8_t> vertices;
    unsigned Stride() const { return key.normal ? sizeof(NormalVertex) : sizeof(Vertex); }
    unsigned VertexCount() const { return unsigned(vertices.size()/Stride()); }
    bool Project(const SDecalInfo&,const TerrainMesh&);
    bool Project(const SDecalInfo&,const std::vector<TerrainVertex>&,
                 const std::vector<TerrainMesh::Chunk>&);
};

} // namespace draw
} // namespace Moho
