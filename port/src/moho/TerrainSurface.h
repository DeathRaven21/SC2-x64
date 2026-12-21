#pragma once
#include "TerrainMesh.h"
#include "TerrainBuffers.h"
#include "D3DResources.h"

namespace Moho {
struct TerrainPass {
    int program=-1;
    // Local materials occupy slots 0..14. The remaining slots come from the
    // current frame, including shadows, depth, water and intelligence.
    enum Slot : unsigned {
        Diffuse1,Diffuse2,Normal1,Normal2,Normal3,Normal4,Mask1,Mask2,Ramp,DetailNormals,
        RNMSlice0,RNMSlice1,RNMSlice2,Environment,LightRamp,DecalDiffuse,DecalNormal,
        Shadow,Depth,Refraction,Reflection,FogIntel,Count
    };
    std::array<ShaderBinding,Count> bindings{};
    void Compile(ShaderBindings&,const TerrainMaterial&,const ShaderDefines&,
                 const std::string& state,bool option,bool globals);          // 0xa17e00
};

struct TerrainSurface {
    using Texture=std::shared_ptr<ID3DTextureSheet>;
    static constexpr unsigned Black=15;
    std::array<Texture,16> textures{};
    ShaderDefines defines;
    bool blend=false,alphaTest=false;
    TerrainPass decals,base,light,z,depth,visibility;
    // The shader library owns the stage lists and render state queries. A
    // missing program disables just that pass, as in the original renderer.
    template<class Library>
    bool Prepare(const TerrainMaterial& material,ID3DDeviceResources& resources,
                 Library& library) {                                          // 0xa14c40
        TerrainSurface next;
        if (!next.Load(material,resources)) return false;
        next.Color(material,library,library.AlphaBlend(material.state));
        next.Depth(material,library,library.AlphaTest(next.decals.program));
        *this=std::move(next);
        return true;
    }
private:
    bool Load(const TerrainMaterial&,ID3DDeviceResources&);
    void Color(const TerrainMaterial&,ShaderBindings&,bool);
    void Depth(const TerrainMaterial&,ShaderBindings&,bool);
};

struct TerrainRenderData {
    TerrainBuffers geometry;
    std::vector<TerrainSurface> surfaces;
    template<class Library>
    bool Upload(const TerrainMesh& mesh,gpg::gal::Device& device,
                ID3DDeviceResources& resources,Library& library) {             // 0xa13220
        TerrainRenderData next;
        if (!next.geometry.Upload(mesh,device)) return false;
        next.surfaces.reserve(mesh.Chunks().size());
        for (auto& chunk:mesh.Chunks())
            if (!next.surfaces.emplace_back().Prepare(chunk.material,resources,library))
                return false;
        *this=std::move(next);
        return true;
    }
};
} // namespace Moho
