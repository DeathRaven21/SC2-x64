#pragma once
#include "TerrainMesh.h"

namespace gpg::gal {
class Device;
class IndexBuffer;
class VertexBuffer;
class VertexFormat;
}

namespace Moho {
gpg::Vector3 DecodeTerrainAxis(std::uint32_t packed);                          // 0x9cef50
void PackTerrainAxis(std::uint8_t* dest,std::uint32_t packed);                 // 0xa12c40

// These three device resources share a lifetime separate from the map's
// CPU data. The latter remains available for culling and device resets.
class TerrainBuffers {
public:
    bool Upload(const TerrainMesh&,gpg::gal::Device&);                         // 0xa13220, geometry phase
    const auto& Format() const { return mFormat; }
    const auto& Vertices() const { return mVertices; }
    const auto& Indices() const { return mIndices; }
private:
    std::shared_ptr<gpg::gal::IndexBuffer> mIndices;
    std::shared_ptr<gpg::gal::VertexBuffer> mVertices;
    std::shared_ptr<gpg::gal::VertexFormat> mFormat;
};
} // namespace Moho
