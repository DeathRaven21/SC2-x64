#include "SceneWater.h"
#include "ShaderPrograms.h"
#include "ShadowMap.h"
#include "gpg/GraphicsBuffer.h"
#include <cstring>

namespace Moho::draw {
SceneWater::SceneWater(Renderer& r,ShaderPrograms& p,ID3DDeviceResources& d,const STIMap& map)
    : renderer(r),shaders(p),resources(d),scene(r,p,d,map) {}

bool SceneWater::Initialize(const std::string& mapDirectory,int level) {
    prepared=active=false;
    quality.Configure(shaders,level);
    if (!quality.Reflections()) {
        raw.reset();
        filtered.reset();
        depth.reset();
        return true;
    }
    if (!scene.LoadLighting(mapDirectory)) return false;
    if (program==-1) {
        program=shaders.GetProgram("/effects/frame.hlsl","Gaussian",{{"SAMPLES","15"}},
                                   "ScreenState",3,true,true);                  // 0x9f867e
        if (program==-1) return false;
        source=shaders.GetBinding(program,"SourceMap","BloomBorderSampler");   // 0x9f8e6d
    }
    if (!source.stages) return false;
    if (!format) format=renderer.GetVertexFormat(3);
    if (!format) return false;
    if (!screen) {
        auto buffer=renderer.CreateVertexBuffer({1,4,32,1});
        if (!buffer) return false;
        static constexpr float quad[4][8]={                                     // 0x9fd9e0
            {-1,-1,1,1,0,1,0,0}, {1,-1,1,1,1,1,1,0},
            {-1, 1,1,1,0,0,0,1}, {1, 1,1,1,1,0,1,1}
        };
        auto* data=buffer->Lock(0,0,0);
        if (!data) return false;
        std::memcpy(data,quad,sizeof quad);
        buffer->Unlock();
        screen=std::move(buffer);
    }
    return true;
}

bool SceneWater::Resize(unsigned w,unsigned h) {
    if (!w || !h) return false;
    if (raw && raw->GetContext().width==w && raw->GetContext().height==h) return true;
    auto first=renderer.CreateRenderTarget({w,h,2});
    auto second=renderer.CreateRenderTarget({w,h,2});
    auto z=renderer.CreateDepthStencilTarget({w,h,3});
    if (!first || !second || !z) return false;
    raw=std::move(first);
    filtered=std::move(second);
    depth=std::move(z);
    return true;
}

bool SceneWater::Prepare(UserFrameReceiver& receiver,ResourceFactoryHost& host,const Camera& camera,
                         float fraction,const CWldTerrainRes& world,TerrainMesh& mesh,
                         const UserMeshOptions& options) {
    prepared=active=false;
    const auto& map=world.Map();
    if (quality.value<0) return false;
    if (quality.Reflections() && map.HasWater() && (world.Flag(0) || world.Flag(1) || world.Flag(2))) {
        auto box=map.Bounds();
        center=(box.low+box.high)*.5f;
        bool reflect=false;
        if (mesh.Cull(camera,center,0,reflect) && reflect) {
            plane.Set(camera,true,map.WaterElevation(),map.WaterParameters()[0]);
            plane.models=world.Flag(0);
            plane.terrain=world.Flag(1);
            plane.sky=world.Flag(2);
            if (plane.models && !scene.UpdateReflection(receiver,host,camera,plane.view,fraction,
                                                        plane.elevation,options)) return false;
            active=true;
        }
    }
    prepared=true;
    return true;
}

bool SceneWater::Ready() const {
    return prepared && (!active || !plane.models || scene.Ready());
}

struct SceneWater::Submission {
    SceneWater& water;
    Renderer& renderer;
    ShaderPrograms& shaders;
    TerrainRenderData& gpu;
    TerrainMesh& mesh;
    SkyDome& sky;
    TerrainTargets targets;
    const std::shared_ptr<Target>& raw;
    const std::shared_ptr<Target>& filtered;
    const std::shared_ptr<gpg::gal::DepthStencilTarget>& depth;
    bool ok=true;

    void Projection(const gpg::Matrix4& m) { shaders.SetViewProjection(m); }
    void Target() { renderer.SetOutput({raw,depth,~0u,~0u}); }
    void Viewport(unsigned w,unsigned h) { renderer.SetViewport({0,0,w,h,0,1}); }
    void Clear() { renderer.Clear(true,true,true,0,1.f,0); }
    void Clip(unsigned index,const gpg::Vector3* point,const gpg::Vector3* normal,
              const gpg::Matrix4* matrix) {
        auto state=renderer.GetPipelineState();
        if (!point) {
            state->SetClipPlane(index,false,nullptr,nullptr,nullptr);
            return;
        }
        D3DXVECTOR3 p(point->x,point->y,point->z),n(normal->x,normal->y,normal->z);
        D3DXMATRIX transform(&matrix->row[0][0]);
        state->SetClipPlane(index,true,&p,&n,&transform);
    }
    void Override(const char* name) {
        const auto& states=shaders.Presets().renderStates;
        auto it=name?states.find(name):states.end();
        shaders.SetOverride(it==states.end()?nullptr:&it->second);
    }
    void Cull(const Camera& camera) {
        bool ignored=false;
        mesh.Cull(camera,water.center,1,ignored);
    }
    void Terrain(const Camera& camera,const TerrainLayer& layer) {
        if (ok) ok=DrawTerrain(renderer,shaders,water.resources,gpu,mesh,camera,layer);
    }
    void Z(const Camera& camera) { Terrain(camera,{1,TerrainPhase::Z,false,false,{}}); }
    void Opaque(const Camera& camera) { Terrain(camera,TerrainLayer::Opaque(1,targets)); }
    void Sky(const Camera& camera) {
        if (ok) ok=sky.Draw(renderer,shaders,water.resources,camera);
    }
    void Models(const Camera& camera,const gpg::Vector4&,float,unsigned,unsigned layers,unsigned waterMask) {
        if (!ok) return;
        water.scene.Reflected(camera,targets,layers,waterMask);
        ok=water.scene.Good();
    }
    void Blended(const Camera& camera) { Terrain(camera,TerrainLayer::Blended(1)); }
    void ClearTextures() { renderer.GetPipelineState()->ClearTextures(); }
    void ScreenOffset(float x,float y) {
        auto& c=shaders.Constants();
        c.SetVector2(ShaderConstants::Device(),c[ShaderSemantic::ScreenTexOffset],x,y);
    }
    void Samples(const gpg::Vector4* v,unsigned n) {
        auto& c=shaders.Constants();
        c.SetVectorArray(ShaderConstants::Device(),c[ShaderSemantic::GaussianSamples],v,n);
    }
    void Filter() {
        if (!ok) return;
        renderer.SetOutput({filtered,depth,~0u,~0u});
        shaders.SetProgram(water.program);
        for (auto slot:*water.source.stages) {
            raw->Bind(slot);
            shaders.SetSampler(slot,water.source.sampler);
        }
        renderer.UnsetIndexBuffer();
        renderer.UnsetVertexBuffer(1);
        renderer.UnsetVertexBuffer(2);
        if (!renderer.SetLayout(water.format)) { ok=false; return; }
        renderer.SetVertexBuffer(0,water.screen,1,0);
        renderer.Draw({5,4,0});
    }
    bool Good() const { return ok; }
};

bool SceneWater::Draw(TerrainRenderData& gpu,TerrainMesh& mesh,const CWldTerrainRes& world,
                      const Camera& camera,TerrainFrame frame,SkyDome& sky,TerrainTargets& inputs,
                      const shadow::MapLayout* shadows) {
    inputs.reflection=nullptr;
    if (!prepared) return false;
    if (!active) return true;
    if (!Resize(frame.width/2,frame.height/2)) return false;
    frame.center=center;
    frame.Apply(shaders,world,camera);
    gpg::gal::OutputContext previous;
    gpg::gal::Viewport viewport;
    renderer.GetOutput(previous);
    renderer.GetViewport(viewport);
    renderer.GetPipelineState()->ClearTextures();
    renderer.BeginScene();
    bool ok=DrawInScene(gpu,mesh,camera,frame.width,frame.height,sky,inputs,shadows,raw,filtered,depth);
    renderer.EndScene();
    renderer.GetPipelineState()->ClearTextures();
    renderer.SetOutput(previous);
    renderer.SetViewport(viewport);
    if (ok) inputs.reflection=filtered.get();
    return ok;
}

// The display head lends its two half-resolution bloom surfaces for this
// pass. The water draw consumes destination before bloom reuses it.
bool SceneWater::DrawInScene(TerrainRenderData& gpu,TerrainMesh& mesh,const Camera& camera,
                             unsigned w,unsigned h,SkyDome& sky,const TerrainTargets& inputs,
                             const shadow::MapLayout* shadows,const std::shared_ptr<Target>& first,
                             const std::shared_ptr<Target>& second,
                             const std::shared_ptr<gpg::gal::DepthStencilTarget>& z) {
    if (!prepared || !active || !first || !second || !z) return false;
    TerrainTargets targets;
    targets.shadow=inputs.shadow;
    targets.shadowDepth=inputs.shadowDepth;
    Submission commands{*this,renderer,shaders,gpu,mesh,sky,targets,first,second,z};
    static const std::array<gpg::Vector4,4> empty{};
    return plane.Draw(commands,w,h,camera,shadows?shadows->offsets:empty);
}
} // namespace Moho::draw
