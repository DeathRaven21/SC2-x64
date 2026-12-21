#pragma once
#include "D3DResources.h"
#include "Geometree.h"
#include <array>
#include <string>

namespace gpg { class Bdf; class BdfIO; }
namespace gpg::gal { class Device; class VertexBuffer; class IndexBuffer; }

namespace Moho::draw {

// Packed map decals have one shared pair of atlases and a tree of ranges
// into the uploaded buffers. A map with no static tree can still receive
// ordinary decals in the player updates.
class GroundDecalAtlas {
    friend class GroundDecalPass;
    struct Vertex {
        gpg::Vector3 position;
        float coordinates[7];
        gpg::Vector3 frame[3];
    };
    static_assert(sizeof(Vertex)==76);
    Geometree tree{0,0,0};
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::array<std::string,2> paths;
    std::array<std::shared_ptr<ID3DTextureSheet>,2> sheets;
    std::shared_ptr<gpg::gal::IndexBuffer> ib;
    std::shared_ptr<gpg::gal::VertexBuffer> vb;
    std::vector<Geometree::Range> visible;

    bool Read(const gpg::Bdf&,std::vector<std::string>*);
    bool Upload(gpg::gal::Device&,ID3DDeviceResources&);
    void Cull(const Frustum&);
public:
    GroundDecalAtlas()=default;
    GroundDecalAtlas(const GroundDecalAtlas&)=delete;
    GroundDecalAtlas& operator=(const GroundDecalAtlas&)=delete;
    void Reset();                                                              // 0xa960b0
    bool Load(gpg::BdfIO&,const char*,std::vector<std::string>* preloads=nullptr);
    const Geometree& Tree() const { return tree; }
    const auto& Ranges() const { return visible; }
    const auto& Textures() const { return paths; }
};
} // namespace Moho::draw
