#pragma once
#include "SkyDome.h"
#include "UnitScene.h"
#include "WaterPass.h"

namespace Moho::draw {
namespace shadow { struct MapLayout; }

// One reflection view per player camera. Terrain, sky and model reflections
// are independent switches in the map. The main pass borrows Filtered()
// until the next draw or resize.
class SceneWater {
    using Renderer=gpg::gal::Renderer;
    using Target=gpg::gal::RenderTarget;
public:
    SceneWater(Renderer&,ShaderPrograms&,ID3DDeviceResources&,const STIMap&);
    bool Initialize(const std::string& mapDirectory,int quality=3);
    bool Prepare(UserFrameReceiver&,ResourceFactoryHost&,const Camera&,float fraction,
                 const CWldTerrainRes&,TerrainMesh&,const UserMeshOptions& options={});
    bool Ready() const;
    bool Draw(TerrainRenderData&,TerrainMesh&,const CWldTerrainRes&,const Camera&,
              TerrainFrame,SkyDome&,TerrainTargets&,const shadow::MapLayout* shadows=nullptr);
    bool DrawInScene(TerrainRenderData&,TerrainMesh&,const Camera&,unsigned w,unsigned h,
                     SkyDome&,const TerrainTargets&,const shadow::MapLayout*,
                     const std::shared_ptr<Target>& source,const std::shared_ptr<Target>& destination,
                     const std::shared_ptr<gpg::gal::DepthStencilTarget>& z);
    void ReleaseTargets() {
        raw.reset();
        filtered.reset();
        depth.reset();
        prepared=active=false;
    }
    int Quality() const { return quality.value; }
    bool Reflecting() const { return active; }
    const auto& Filtered() const { return filtered; }
    UnitScene::Statistics Counts() const { return active && plane.models?scene.Counts():UnitScene::Statistics{}; }
private:
    struct Submission;
    bool Resize(unsigned width,unsigned height);
    Renderer& renderer;
    ShaderPrograms& shaders;
    ID3DDeviceResources& resources;
    UnitScene scene;
    water::Quality quality;
    water::Reflection plane;
    gpg::Vector3 center{};
    bool active=false,prepared=false;
    int program=-1;
    ShaderBinding source{};
    std::shared_ptr<Target> raw,filtered;
    std::shared_ptr<gpg::gal::DepthStencilTarget> depth;
    std::shared_ptr<gpg::gal::VertexFormat> format;
    std::shared_ptr<gpg::gal::VertexBuffer> screen;
};
} // namespace Moho::draw
