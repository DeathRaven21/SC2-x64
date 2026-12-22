#pragma once
#include "WldTerrainRes.h"
#include "GroundDecalAtlas.h"
#include "SkyDome.h"
#include "TerrainMesh.h"
#include <map>
#include <stdexcept>
#include <string>

namespace Moho {
struct CWldTerrainRes::State {
    // Release the geometry and texture references before the sky and owned
    // simulation map. A map passed by reference remains with its caller.
    std::unique_ptr<STIMap> owned;
    draw::SkyDome sky;
    using Texture=std::pair<std::string,std::shared_ptr<ID3DTextureSheet>>;
    std::map<std::string,Texture> textures;
    PendingAreas changes;
    std::unique_ptr<draw::GroundDecalAtlas> decals;
    std::unique_ptr<TerrainMesh> mesh;
};

namespace detail {
inline void CheckTerrainChangeCount(std::size_t count) {                        // 0xa98650
    if (count>=0x0fffffffu) throw std::length_error("list<T> too long");
}
}
} // namespace Moho
