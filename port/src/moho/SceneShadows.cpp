#include "SceneShadows.h"
#include "ShadowPlanes.h"
#include "SceneRender.h"
#include "CameraImpl.h"
#include "ShaderPrograms.h"
#include "STIMap.h"
#include "TerrainDraw.h"
#include "WldTerrainRes.h"

namespace Moho::draw {
SceneShadows::SceneShadows(Renderer& r,ShaderPrograms& p,ID3DDeviceResources& d,const STIMap& terrain)
    : renderer(r),shaders(p),resources(d),models(terrain.Width(),terrain.Height()) {}

bool SceneShadows::Initialize(const std::string& mapDirectory,int quality) {
    const auto& heads=renderer.GetContext().heads;
    return !heads.empty() && Initialize(mapDirectory,quality,heads.front());
}

bool SceneShadows::Initialize(const std::string& mapDirectory,int quality,const gpg::gal::Head& head) {
    prepared=false;
    order.clear();
    groups.clear();
    queue.groups.clear();
    models.Clear();
    projection={};
    layout.Select(head,quality);
    reset=!layout.Enabled();
    color=renderer.CreateRenderTarget(layout.color);
    depth=renderer.CreateDepthStencilTarget(layout.depth);
    if (!color || !depth) return false;
    layout.Configure(shaders);
    return !layout.Enabled() || lighting.Load(resources,mapDirectory);
}

bool SceneShadows::Prepare(UserFrameReceiver& receiver,ResourceFactoryHost& host,const CameraImpl& camera,
                           float fraction,const CWldTerrainRes& environment,const UserMeshOptions& options) {
    prepared=false;
    stats={};
    order.clear();
    if (!color || !depth) return false;
    if (!layout.Enabled()) {
        prepared=true;
        return true;
    }
    time=(float(receiver.tick)+fraction-1.f)*.1f;
    wind=environment.WindDirection();
    shadow::LightView light;
    auto& view=camera.View();
    light.Set(view,environment.SunDirection());
    // Only replace the query hull. LOD and animation distance are still
    // relative to the player's camera, even outside the visible frustum.
    Camera query=view;
    query.world=light.Volume();
    models.Prepare(receiver,host,query,fraction,options);
    auto& visible=models.Visible();
    stats.visible=unsigned(visible.size());
    std::vector<shadow::Caster> candidates;
    shadow::Casters<UnitQueue::Object> lookup;
    candidates.reserve(visible.size());
    lookup.reserve(2000);                                                     // 0xa0d956
    for (auto& object:visible) {
        if (!object.mesh->castShadow) continue;
        auto [box,radius]=SampleModelBounds(*object.mesh);
        candidates.push_back({box,radius});
        shadow::AppendCaster(lookup,&object);
    }
    stats.eligible=unsigned(candidates.size());
    shadow::Settings settings;
    settings.quality=layout.quality;
    settings.fitPercent=SceneRenderSettings::shadowFitPercent;
    settings.clip=SceneRenderSettings::shadowUseClippingBox;
    settings.overrideDepth=SceneRenderSettings::shadowDepthOverride;
    settings.depthOverride=SceneRenderSettings::shadowDepth;
    light.Fit(view,environment.ParameterC4(),camera.Distance(),camera.MaxDistance(),
              settings,candidates,projection);
    std::vector<UnitQueue::Object> selected;
    selected.reserve(projection.indices.size());
    for (auto i:projection.indices) selected.push_back(*lookup[i]);
    stats.casters=unsigned(selected.size());
    queue.Build(selected,1,0);
    for (auto& item:groups) item.second.selected=false;
    for (const auto& entry:queue.groups) {
        auto& group=groups[entry.key];
        group.water=unsigned(entry.key.water);
        group.selected=true;
        if (!group.batch.Prepare(renderer,shaders,resources,lighting,entry.models)) return false;
        order.push_back(&group);
    }
    for (auto it=groups.begin();it!=groups.end();) {
        if (!it->second.selected) it=groups.erase(it);
        else ++it;
    }
    stats.groups=unsigned(order.size());
    prepared=true;
    return true;
}

bool SceneShadows::Ready() const {
    bool ready=prepared;
    for (auto* group:order) if (!group->batch.Ready()) ready=false;
    return ready;
}

struct SceneShadows::Submission {
    SceneShadows& scene;
    Renderer& renderer;
    ShaderPrograms& shaders;

    void Sampling(const gpg::Matrix4& sample,const gpg::Vector4& depth,
                  const std::array<gpg::Vector4,4>& offsets) {
        auto& c=shaders.Constants();
        auto* device=ShaderConstants::Device();
        using S=ShaderSemantic;
        c.SetMatrix(device,c[S::Shadow],sample);
        c.SetVector(device,c[S::ShadowDepth],depth);
        c.SetVectorArray(device,c[S::GaussianSamples],offsets.data(),4);
    }
    void Clear(bool color,bool depth,bool stencil,unsigned rgba,float z,unsigned mask) {
        renderer.Clear(color,depth,stencil,rgba,z,mask);
    }
    void Viewport(unsigned x,unsigned y,unsigned w,unsigned h,float lo,float hi) {
        renderer.SetViewport({x,y,w,h,lo,hi});
    }
    void Override(const char* name) {
        const auto& states=shaders.Presets().renderStates;
        auto it=name?states.find(name):states.end();
        shaders.SetOverride(it==states.end()?nullptr:&it->second);
    }
    void OrthoDepth(gpg::Vector4 depth) {
        auto& c=shaders.Constants();
        c.SetVector(ShaderConstants::Device(),c[ShaderSemantic::OrthoDepth],depth);
    }
    bool Casters(const gpg::Matrix4& render,unsigned waterMask) {
        auto& c=shaders.Constants();
        c.SetVector3(ShaderConstants::Device(),c[ShaderSemantic::WindDirection],scene.wind);
        shaders.SetTime(scene.time);
        shaders.SetViewProjection(render);
        for (auto* group:scene.order) {
            if (!(group->water&waterMask)) continue;
            if (!group->batch.Draw(renderer,shaders,{nullptr,nullptr,nullptr,true},false,scene.stats.draws))
                return false;
        }
        return true;
    }
};

bool SceneShadows::Draw(TerrainTargets& inputs) {
    inputs.shadow=nullptr;
    inputs.shadowDepth=nullptr;
    if (!prepared) return false;
    if (!layout.Enabled() && !reset) return true;
    gpg::gal::OutputContext previous;
    gpg::gal::Viewport viewport;
    renderer.GetOutput(previous);
    renderer.GetViewport(viewport);
    renderer.GetPipelineState()->ClearTextures();
    renderer.BeginScene();
    bool ok=DrawInScene(inputs);
    renderer.EndScene();
    renderer.GetPipelineState()->ClearTextures();
    renderer.SetOutput(previous);
    renderer.SetViewport(viewport);
    return ok;
}

// Called between the viewport's BeginScene and EndScene. The subsequent
// depth pass rebinds its own viewport and targets.
bool SceneShadows::DrawInScene(TerrainTargets& inputs) {
    inputs.shadow=nullptr;
    inputs.shadowDepth=nullptr;
    if (!prepared) return false;
    if (!layout.Enabled() && !reset) return true;
    stats.draws=0;
    renderer.SetOutput({color,depth,~0u,~0u});
    Submission commands{*this,renderer,shaders};
    if (!layout.Draw(commands,projection,order.empty())) return false;
    reset=false;
    if (!layout.Enabled()) return true;
    if (layout.depth.asTexture) inputs.shadowDepth=depth.get();
    else inputs.shadow=color.get();
    return true;
}
} // namespace Moho::draw
