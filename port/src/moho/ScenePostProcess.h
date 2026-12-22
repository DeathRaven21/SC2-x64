#pragma once
#include "BloomPass.h"
#include "TerrainView.h"

namespace Moho { class WRenViewport; }
namespace Moho::draw {
namespace post { struct MapSettings; }

// One post-processing chain per renderer and shader library. Read the map
// settings during world creation. Call TerrainView::Resize with preserveAlpha
// enabled, then pass NeedsDepth() to TerrainView::Draw.
// Composite after drawing the world and before refractive particles and UI.
class ScenePostProcess {
    struct Resources;
    template<class T> struct Submission;
    std::unique_ptr<Resources> resources;
    post::Settings settings;
    post::Looks paths;
public:
    ScenePostProcess();
    ~ScenePostProcess();
    ScenePostProcess(const ScenePostProcess&)=delete;
    ScenePostProcess& operator=(const ScenePostProcess&)=delete;

    bool bloom=true,stars=true,colorCorrect=true,depthOfField=true;
    bool ReadInfo(const gpg::Bdf&);
    bool ApplySettings(const post::MapSettings&);
    bool NeedsDepth() const { return depthOfField && settings.focus.enabled; }
    const post::Settings& Settings() const { return settings; }
    const post::Looks& Looks() const { return paths; }
    bool Composite(gpg::gal::Renderer&,ShaderPrograms&,ID3DDeviceResources&,
                   const TerrainView&,const Camera&,float focusDistance,bool fog);
    bool CompositeHead(WRenViewport&,ShaderPrograms&,unsigned head,bool fog,bool depth) const;
    void Reset();
};
} // namespace Moho::draw
