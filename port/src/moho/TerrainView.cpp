#include "TerrainView.h"
#include "ShaderPrograms.h"
#include "FrameDump.h"
#include "gpg/Texture.h"

namespace Moho::draw {
bool TerrainView::Resize(Renderer& renderer,unsigned w,unsigned h) {
    return Resize(renderer,w,h,false);
}

bool TerrainView::Resize(Renderer& renderer,unsigned w,unsigned h,bool preserveAlpha) {
    if (!w || !h) return false;
    // The player draws to A8R8G8B8 and copies to format 2 at 0x9ffac1.
    // Bloom extraction samples the alpha written by world shaders.
    const unsigned format=preserveAlpha ? 2u : 3u;
    if (w==width && h==height && color && color->GetContext().format==format &&
        refraction && linearDepth && z) return true;
    TerrainView next;
    next.width=w;
    next.height=h;
    next.color=renderer.CreateRenderTarget({w,h,format});
    next.refraction=renderer.CreateRenderTarget({w,h,format});
    next.linearDepth=renderer.CreateRenderTarget({w,h,9});
    next.z=renderer.CreateDepthStencilTarget({w,h,3});
    if (!next.color || !next.refraction || !next.linearDepth || !next.z) return false;
    *this=std::move(next);
    return true;
}

// The windowed player presents directly through the GAL renderer. Follow
// the same head-zero copy and CPU texture reuse as SceneHead and FrameDump.
void TerrainView::DumpFrame(Renderer& renderer,std::shared_ptr<gpg::gal::Texture>& scratch) const {
    auto& dump=FrameDump::Get();
    if (!refraction || !dump.BeginFrame()) return;
    renderer.Stretch(renderer.GetHeadOutput(0).colors[0],refraction,nullptr,nullptr,true);
    auto format=refraction->GetContext().format;
    if (!scratch || scratch->GetContext().width!=width || scratch->GetContext().height!=height ||
        scratch->GetContext().format!=format) {
        gpg::gal::TextureContext spec;
        spec.source=2;
        spec.width=width;
        spec.height=height;
        spec.format=format;
        spec.usage=3; // system memory, like CD3DDeviceResources::Readback
        spec.levels=1;
        scratch=renderer.CreateTexture(spec);
    }
    if (scratch) renderer.Readback(refraction,scratch);
    auto file=dump.NextName();
    if (scratch) WriteFrameBitmap(renderer,scratch,file);
}

struct TerrainView::Submission {
    TerrainView& target;
    Renderer& renderer;
    ShaderPrograms& shaders;
    ID3DDeviceResources& resources;
    TerrainRenderData& gpu;
    TerrainMesh& mesh;
    TerrainTargets& inputs;
    SceneGeometry* geometry;
    TerrainLights* lights;
    bool ok=true;

    void BindDepth(unsigned) {
        renderer.SetOutput({target.linearDepth,target.z,~0u,~0u});
    }
    void Viewport(unsigned x,unsigned y,unsigned w,unsigned h,float a,float b) {
        renderer.SetViewport({x,y,w,h,a,b});
    }
    void Clear(bool c,bool d,bool s,unsigned argb,float z,unsigned mask) {
        renderer.Clear(c,d,s,argb,z,mask);
    }
    void SetOrthoDepth(gpg::Vector4 v) {
        auto& c=shaders.Constants();
        c.SetVector(ShaderConstants::Device(),c[ShaderSemantic::OrthoDepth],v);
    }
    void Terrain(const Camera& camera,const TerrainLayer& layer) {
        if (ok) ok=DrawTerrain(renderer,shaders,resources,gpu,mesh,camera,layer,lights);
    }
    bool IsHeadDepth(unsigned head) { return renderer.GetHeadOutput(head).depth==target.z; }
    bool Decals(const Camera& camera,unsigned head) {
        return ok && geometry && geometry->ProjectDecals(camera,head,inputs);
    }
    void Override(const char* name) {
        const auto& states=shaders.Presets().renderStates;
        auto i=name?states.find(name):states.end();
        shaders.SetOverride(i==states.end()?nullptr:&i->second);
    }
    void Objects(const Camera& camera,gpg::gal::RenderTarget* fog,bool water,unsigned mask) {
        if (ok && geometry) geometry->Depth(camera,fog,water,mask);
    }
};

bool TerrainView::Draw(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       TerrainRenderData& gpu,TerrainMesh& mesh,const CWldTerrainRes& map,
                       const Camera& camera,TerrainFrame frame,unsigned background,
                       TerrainTargets inputs,SceneGeometry* geometry,TerrainLights* lights) {
    return Draw(renderer,shaders,resources,gpu,mesh,map,camera,frame,background,
                inputs,geometry,lights,false);
}

bool TerrainView::Draw(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       TerrainRenderData& gpu,TerrainMesh& mesh,const CWldTerrainRes& map,
                       const Camera& camera,TerrainFrame frame,unsigned background,
                       TerrainTargets inputs,SceneGeometry* geometry,TerrainLights* lights,bool depthOfField) {
    return Draw(renderer,shaders,resources,gpu,mesh,map,camera,frame,background,
                inputs,geometry,lights,depthOfField,{});
}

bool TerrainView::Draw(Renderer& renderer,ShaderPrograms& shaders,ID3DDeviceResources& resources,
                       TerrainRenderData& gpu,TerrainMesh& mesh,const CWldTerrainRes& map,
                       const Camera& camera,TerrainFrame frame,unsigned background,
                       TerrainTargets inputs,SceneGeometry* geometry,TerrainLights* lights,bool depthOfField,
                       const RangeProjection& ranges,const gpg::gal::OutputContext* multisample) {
    if (!color || !refraction || !linearDepth || !z) return false;
    if (multisample && (!multisample->colors[0] || !multisample->depth ||
        multisample->colors[0]->GetContext().width!=width ||
        multisample->colors[0]->GetContext().height!=height)) return false;
    const auto& scene=multisample ? multisample->colors[0] : color;
    // Original world target +0xcb0 stores visibility in green (0x9ffb87).
    // Preserve the single-channel path when the caller needs only depth.
    const unsigned format=inputs.fogIntel ? 7u : 9u;
    if (linearDepth->GetContext().format!=format) {
        auto target=renderer.CreateRenderTarget({width,height,format});
        if (!target) return false;
        linearDepth=std::move(target);
    }
    frame.width=width;
    frame.height=height;
    auto box=map.Map().Bounds();
    frame.center={(box.low.x+box.high.x)*.5f,(box.low.y+box.high.y)*.5f,(box.low.z+box.high.z)*.5f};
    bool reflect=false;
    bool water=mesh.Cull(camera,frame.center,0,reflect) && map.Map().HasWater();
    if (!reflect) inputs.reflection=nullptr;
    if (lights) lights->Cull(camera.world);
    frame.Apply(shaders,map,camera);

    gpg::gal::OutputContext previous;
    renderer.GetOutput(previous);
    gpg::gal::Viewport viewport{};
    renderer.GetViewport(viewport);
    Submission host{*this,renderer,shaders,resources,gpu,mesh,inputs,geometry,lights};
    SceneDepth depth{0,width,height,true,geometry!=nullptr,water,inputs.fogIntel!=nullptr,
                     depthOfField,inputs.fogIntel};
    renderer.BeginScene();
    depth.Draw(camera,host);
    // SceneWorld submits ranges after visibility and depth, before both
    // the opaque terrain and water sample their common map texture.
    if (host.ok && ranges) host.ok=ranges(inputs);
    renderer.EndScene();
    if (multisample) renderer.SetOutput(*multisample);
    else renderer.SetOutput({color,z,~0u,~0u});
    renderer.SetViewport({0,0,width,height,0,1});
    renderer.BeginScene();
    // SceneWorld (0xa02c38..0xa02d45) reuses the terrain depths unless the
    // window has a separate multisampled depth buffer. In that case draw Z
    // again there, leaving the single-sample depth map available to shaders.
    renderer.Clear(true,multisample!=nullptr,multisample!=nullptr,background,1.f,0);
    if (multisample) {
        TerrainTargets depthInputs;
        depthInputs.fogIntel=depth.fogIntel;
        host.Terrain(camera,{0,TerrainPhase::Z,false,false,depthInputs});
    }
    host.Terrain(camera,TerrainLayer::Opaque(0,inputs));
    if (host.ok && geometry) geometry->Opaque(camera,inputs);
    host.Terrain(camera,TerrainLayer::Blended(0));
    renderer.EndScene();
    if (host.ok && water) {
        renderer.Stretch(scene,refraction,nullptr,nullptr,false);
        inputs.depth=linearDepth.get();
        inputs.refraction=refraction.get();
        renderer.BeginScene();
        host.Terrain(camera,TerrainLayer::Water(inputs));
        renderer.EndScene();
    }
    if (host.ok && geometry) {
        renderer.BeginScene();
        geometry->Blended(camera,inputs);
        renderer.EndScene();
    }
    if (host.ok && multisample) renderer.Stretch(scene,color,nullptr,nullptr,false);
    renderer.GetPipelineState()->ClearTextures();
    renderer.SetOutput(previous);
    renderer.SetViewport(viewport);
    return host.ok;
}
} // namespace Moho::draw
