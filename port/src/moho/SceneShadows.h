#pragma once
#include "ShadowMap.h"
#include "UnitDraw.h"
#include "UnitModelSet.h"
#include <map>

namespace Moho {
class CameraImpl;
class CWldTerrainRes;
class STIMap;
namespace draw {
struct TerrainTargets;

// Keep one shadow queue per player view. Its caster frustum can contain
// geometry outside the main pass. Draw publishes borrowed sampler targets
// for the subsequent TerrainView and UnitScene passes.
class SceneShadows {
    using Renderer=gpg::gal::Renderer;
public:
    struct Statistics { unsigned visible=0,eligible=0,casters=0,groups=0,draws=0; };
    SceneShadows(Renderer&,ShaderPrograms&,ID3DDeviceResources&,const STIMap&);
    bool Initialize(const std::string& mapDirectory,int quality=2);
    bool Initialize(const std::string& mapDirectory,int quality,const gpg::gal::Head&);
    bool Prepare(UserFrameReceiver&,ResourceFactoryHost&,const CameraImpl&,float fraction,
                 const CWldTerrainRes&,const UserMeshOptions& options={});
    bool Ready() const;
    bool Draw(TerrainTargets&);                                             // 0xa0f040
    bool DrawInScene(TerrainTargets&);
    void ReleaseTargets() {
        order.clear();
        groups.clear();
        queue.groups.clear();
        color.reset();
        depth.reset();
        prepared=false;
    }
    const Statistics& Counts() const { return stats; }
    const shadow::MapLayout& Layout() const { return layout; }
    const shadow::Projection& Projection() const { return projection; }
private:
    struct Group { UnitDraw batch; bool selected=false; unsigned char water=0; };
    struct Submission;
    Renderer& renderer;
    ShaderPrograms& shaders;
    ID3DDeviceResources& resources;
    UnitLighting lighting;
    UnitModelSet models;
    UnitQueue queue;
    std::map<UnitQueue::Key,Group> groups;
    std::vector<Group*> order;
    shadow::MapLayout layout;
    shadow::Projection projection{};
    std::shared_ptr<gpg::gal::RenderTarget> color;
    std::shared_ptr<gpg::gal::DepthStencilTarget> depth;
    bool prepared=false,reset=false;
    Statistics stats{};
    float time=0;
    gpg::Vector3 wind{};
};
} // namespace draw
} // namespace Moho
