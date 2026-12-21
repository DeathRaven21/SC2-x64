#pragma once
#include "Geometree.h"
#include "ShaderBindings.h"
#include <array>
#include <optional>

namespace gpg { class Bdf; }
namespace Moho {
namespace draw { struct Camera; }

// Vertex format 3 is already packed for the terrain shader. UV0 is FLOAT16_2,
// UV1 is SHORT2N, and the tangent frame is three DEC3N values.
struct TerrainVertex {
    gpg::Vector3 position;
    std::uint16_t uv[2];
    std::int16_t uvLight[2];
    std::uint32_t normal,tangent,binormal;
};
static_assert(sizeof(TerrainVertex)==32);

struct TerrainMaterial {
    std::string name,effect,technique,state;
    ShaderDefines defines;
    // An explicitly empty path still occupies a preload slot. Absent entries
    // can instead select the built-in environment or light ramp.
    std::array<std::optional<std::string>,13> textures;
    std::string RnmSlice(unsigned index) const;                                // 0xa12d80
    using Request=std::pair<unsigned,std::string>;
    std::vector<Request> TextureRequests() const;
    void AppendTextures(std::vector<std::string>&) const;                     // 0xa144d0
    float scrollU=0,scrollV=0;
    bool water=false;                                                         // 0xa12d40
    bool infinite=false;                                                      // 0xa12d50
    bool reflect=false;                                                       // 0xa12d60
};

// One tree and material per chunk. The two view slots retain their own lists
// across calls and share the underlying mesh and material storage.
class TerrainMesh {
public:
    using Range=draw::Geometree::Range;
    struct Chunk {
        draw::Geometree tree;
        TerrainMaterial material;
        std::array<std::vector<Range>,2> visible;
        Chunk(unsigned render,unsigned collision,float diagonal)
            : tree(render,collision,diagonal) {}
    };

    static std::unique_ptr<TerrainMesh> Load(const gpg::Bdf&,                     // 0xa12ec0
        std::vector<std::string>* preloads=nullptr);
    TerrainMesh(const TerrainMesh&)=delete;
    TerrainMesh& operator=(const TerrainMesh&)=delete;
    const auto& Vertices() const { return mVertices; }
    const auto& Indices() const { return mIndices; }
    const auto& Chunks() const { return mChunks; }

    // A preceding pass may already have requested a reflection. Culling can
    // set that request but never clears it.
    bool Cull(const draw::Camera&,gpg::Vector3 origin,unsigned view,bool& reflect); // 0xa13560
private:
    TerrainMesh()=default;
    std::vector<TerrainVertex> mVertices;
    std::vector<std::uint32_t> mIndices;
    std::vector<Chunk> mChunks;
};
} // namespace Moho
