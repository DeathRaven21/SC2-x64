#pragma once
#include "TerrainView.h"
#include "UnitDraw.h"
#include "MeshRenderer.h"
#include "UnitModelSet.h"
#include "UnitSubmission.h"
#include <map>

namespace Moho::draw {

// Per-view, per-session unit resources. The receiver owns the current
// simulation snapshot. Models retain their interpolated pose and geometry.
class UnitScene : public SceneGeometry {
public:
    struct Statistics { unsigned models=0,groups=0,depth=0,opaque=0,blended=0; };

    UnitScene(gpg::gal::Renderer&,ShaderPrograms&,ID3DDeviceResources&,const STIMap&);
    bool LoadLighting(const std::string& mapDirectory);
    bool Update(UserFrameReceiver&,ResourceFactoryHost&,const Camera&,float fraction,
                const UserMeshOptions& options={},const TerrainLights* lights=nullptr);
    bool Update(UserFrameReceiver&,ResourceFactoryHost&,const Camera&,float fraction,
                const UserMeshOptions&,const TerrainLights*,const std::vector<UnitQueue::Object>& extra);
    bool UpdateReflection(UserFrameReceiver&,ResourceFactoryHost&,const Camera& main,
                          const Camera& reflected,float fraction,float elevation,
                          const UserMeshOptions& options={});
    bool Ready() const;
    std::vector<std::shared_ptr<ID3DTextureSheet>> PendingTextures() const;
    bool Good() const { return good; }
    const Statistics& Counts() const { return stats; }
    const UserMesh* Find(unsigned id) const;
    UserMesh* LookupMesh(const UserEntity& entity) { return models.LookupMesh(entity); }
    const UnitQueue& Queue() const { return queue; }

    bool ProjectDecals(const Camera&,unsigned,TerrainTargets&) override { return false; }
    void Depth(const Camera&,gpg::gal::RenderTarget* fogIntel,bool water,unsigned mask) override;
    void DrawLayer(const Camera&,const TerrainTargets&,bool water,unsigned layers,unsigned waterMask);
    void Opaque(const Camera&,const TerrainTargets&) override;
    void Reflected(const Camera&,const TerrainTargets&,unsigned layers,unsigned waterMask);
    void Blended(const Camera&,const TerrainTargets&) override;

private:
    struct Group {
        UnitColors colors;
        UnitDraw batch;
        bool visible=false;
        UnitGroupFlags flags;
    };
    struct Submission;
    bool PrepareBatches(UserFrameReceiver&,ResourceFactoryHost&,const Camera&,float,
                        const UserMeshOptions&,const TerrainLights*,unsigned pass,float elevation,
                        const std::vector<UnitQueue::Object>* extra=nullptr);
    void Submit(const Camera&,const UnitInputs&,const UnitSubmission&,unsigned& count);
    gpg::gal::Renderer& renderer;
    ShaderPrograms& shaders;
    ID3DDeviceResources& resources;
    UnitLighting lighting;
    const STIMap& map;
    UnitModelSet models;
    UnitQueue queue;
    std::map<UnitQueue::Key,Group> groups;
    std::vector<Group*> order;
    bool good=false,waterVisible=false;
    Statistics stats{};
    struct StreamOwner final : MeshRenderer::Owner {
        UnitScene& scene;
        explicit StreamOwner(UnitScene& view):scene(view) {}
        void ResetStreams(bool release) override;
    } streamOwner{*this};
};
} // namespace Moho::draw