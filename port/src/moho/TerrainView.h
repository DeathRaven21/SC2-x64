#pragma once
#include "SceneDepth.h"
#include "TerrainFrame.h"
#include "gpg/Renderer.h"
#include <functional>

namespace Moho::draw {

// A player may replace the map visibility texture with its range mask
// once the depth pass has consumed visibility. Other views keep their inputs.
using RangeProjection=std::function<bool(TerrainTargets&)>;

// Borrow the higher-level scene queues while submitting a view. A decal
// projection can supply both diffuse and normal targets for the ground pass.
struct SceneGeometry {
    virtual ~SceneGeometry()=default;
    virtual bool ProjectDecals(const Camera&,unsigned head,TerrainTargets&)=0;
    virtual void Depth(const Camera&,gpg::gal::RenderTarget* fogIntel,bool water,unsigned mask)=0;
    virtual void Opaque(const Camera&,const TerrainTargets&)=0;
    virtual void Blended(const Camera&,const TerrainTargets&)=0;
};

// One set of offscreen surfaces for a view of the world. Geometry and material
// data can be shared between multiple views. Resize replaces all four targets.
class TerrainView {
    using Renderer=gpg::gal::Renderer;
    unsigned width=0,height=0;
    std::shared_ptr<gpg::gal::RenderTarget> color,refraction,linearDepth;
    std::shared_ptr<gpg::gal::DepthStencilTarget> z;
    struct Submission;
    friend class ScenePostProcess; // reuses refraction after water submission
public:
    bool Resize(Renderer&,unsigned width,unsigned height);
    bool Resize(Renderer&,unsigned width,unsigned height,bool preserveAlpha);
    const auto& Color() const { return color; }
    const auto& DepthStencil() const { return z; }
    const auto& DepthMap() const { return linearDepth; }
    // The refraction target is free after the final HUD pass.
    void DumpFrame(Renderer&,std::shared_ptr<gpg::gal::Texture>& scratch) const;

    // Compose ground, water, and optional scene queues without presenting.
    bool Draw(Renderer&,ShaderPrograms&,ID3DDeviceResources&,TerrainRenderData&,
              TerrainMesh&,const CWldTerrainRes&,const Camera&,TerrainFrame,
              unsigned background,TerrainTargets inputs={},SceneGeometry* geometry=nullptr,
              TerrainLights* lights=nullptr);
    bool Draw(Renderer&,ShaderPrograms&,ID3DDeviceResources&,TerrainRenderData&,
              TerrainMesh&,const CWldTerrainRes&,const Camera&,TerrainFrame,
              unsigned background,TerrainTargets,SceneGeometry*,TerrainLights*,bool depthOfField);
    bool Draw(Renderer&,ShaderPrograms&,ID3DDeviceResources&,TerrainRenderData&,
              TerrainMesh&,const CWldTerrainRes&,const Camera&,TerrainFrame,
              unsigned background,TerrainTargets,SceneGeometry*,TerrainLights*,bool depthOfField,
              const RangeProjection&,const gpg::gal::OutputContext* multisample=nullptr);
};
} // namespace Moho::draw