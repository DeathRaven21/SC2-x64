#include "SceneRenderer.h"
#include "BatchAtlas.h"
#include "CommandFeedback.h"
#include "FrameDump.h"
#include "GroundDecals.h"
#include "PrimBatcher.h"
#include "RangeLayers.h"
#include "RangeOverlayLua.h"
#include "SceneLights.h"
#include "ScenePostProcess.h"
#include "SceneShadows.h"
#include "SceneSnapshot.h"
#include "SceneWater.h"
#include "SceneWorld.h"
#include "SelectionBrush.h"
#include "ShaderPrograms.h"
#include "UserFrame.h"
#include "VisionPass.h"

namespace Moho::draw {
RenderViewportHost::World SceneRenderer::GetWorld() const {
    auto* world=environment;
    if (!world) return {};
    return {&world->terrain.Map(),&world->sky,world->decalTargets};
}

void SceneRenderer::Capture(int row,int col,bool preview,std::shared_ptr<ID3DRenderTarget> copy) {
    if (copy) SaveSnapshot(Device(),state,row,col,preview,std::move(copy));
}

struct SceneRenderer::Submission {
    using Clock=SceneFrameTime;
    using S=SceneRenderSettings;
    using Key=ShaderSemantic;
    SceneRenderer& owner;
    WRenViewport& window;
    CD3DDevice& device;
    ShaderPrograms& library;
    gpg::gal::Renderer& renderer;
    unsigned head;
    SceneEnvironment* world=nullptr;
    ScenePlayer* player=nullptr;
    TerrainTargets textures{};
    bool begun=false;

    ~Submission() {
        // No camera may retain the address of the stack snapshot, even on
        // a failed device submission or a throwing UI callback.
        Current(nullptr,nullptr);
        owner.head.view.camera=nullptr;
        if (begun) device.EndScene();
    }
    void Require(bool ok) { if (!ok) owner.good=false; }
    void Atlas(bool ui) { if (window.atlas) window.atlas->SetUI(ui); }
    void WaterQuality(int requested) {
        water::Quality quality{window.waterQuality};
        quality.Configure(library,requested,CD3DDevice::waterFidelitySupported);
        window.waterQuality=quality.value;
    }
    void StartUI(unsigned h) { if (owner.beginUI) owner.beginUI(h); }
    void FinishUI(unsigned h) {
        if (owner.finishUI && window.batch) owner.finishUI(h,*window.batch);
    }
    void Wireframe(bool on) { renderer.GetPipelineState()->SetWireframe(on); }
    void Begin() { device.BeginScene();begun=true; }
    void Clear(unsigned h) { device.Clear(h,true,0,1,0); }
    void RefreshRanges() {
        if (owner.player) window.ranges.SetActive(owner.player->filters.OverlayNames());
    }
    const CWldTerrainRes* World() const {
        return owner.environment?&owner.environment->terrain:nullptr;
    }
    void Set(Key k,gpg::Vector3 v) {
        auto& c=library.Constants();
        c.SetVector3(ShaderConstants::Device(),c[k],v);
    }
    void Set(Key k,gpg::Vector4 v) {
        auto& c=library.Constants();
        c.SetVector(ShaderConstants::Device(),c[k],v);
    }
    void Pair(Key k,float x,float y) {
        auto& c=library.Constants();
        c.SetVector2(ShaderConstants::Device(),c[k],x,y);
    }
    auto FogHeight() const { return owner.environment->vision.FogHeight(); }
    auto IntelHeight() const { return owner.environment->vision.IntelHeight(); }
    WindowSize HeadSize(unsigned h) { return owner.HeadSize(h); }
    void ScreenOffset(float x,float y) { Pair(Key::ScreenTexOffset,x,y); }
    void Tile(Camera& camera,int row,int col) { camera.SetProjection(SnapProjection(camera,row,col)); }
    void Current(ViewportIndicators* v,const Camera* c) {
        window.currentView=v;
        window.currentCamera=c;
    }
    void DrawView(ViewportIndicators& v,const SceneView& view,gpg::Vector3 sun) {
        world=owner.environment;
        player=owner.player;
        if (!world || !v.camera) return;
        textures={};
        SceneWorld::Draw(*this,world->terrain,view,sun,window.waterQuality);
    }
    void Hud(unsigned h,WindowSize size) { owner.hud.Draw(window,h,size); }
    void End() { begun=false;device.EndScene(); }
    void Reset() { Mask(0,0); }
    void Dump() { FrameDump::Capture(device,window.targets.refraction[0].get()); }

    void ViewProjection(const gpg::Matrix4& m) { library.SetViewProjection(m); }
    void SetTime(float time) { library.SetTime(time); }
    float EyeRange() const { return window.currentView->EyeRange(); }
    float Distance() const { return window.currentView->Distance(); }
    float MaxDistance() const { return window.currentView->MaxDistance(); }
    post::Focus Focus() const { return world->post.Settings().focus; }
    void DepthOfField(float x,float y) { Pair(Key::DepthOfFieldValues,x,y); }
    void Sharpen(gpg::Vector4 v) { Set(Key::SharpenValues,v); }
    void Mask(unsigned a,unsigned b) { renderer.SlotDC(a,b); }
    TerrainLights* DynamicLights() const { return world->lights?world->lights->Lights():nullptr; }
    void Lights(const Camera& camera) {
        if (!world->lights || !player) return;
        world->lights->Prepare(player->frame,camera,Clock::fraction);
        world->lights->Bind(library);
    }
    void Models(const Camera& camera) {
        if (player)
            Require(world->units.Update(player->frame,world->resources,camera,Clock::fraction,{},DynamicLights()));
    }
    bool PrepareShadows(gpg::Vector3,float) {
        if (!world->shadows || !player) return false;
        return world->shadows->Prepare(player->frame,world->resources,window.currentView->CurrentCamera(),
                                       Clock::fraction,world->terrain);
    }
    void WaterPlane(float elevation,bool shadow) {
        D3DXVECTOR3 point(0,elevation,0),normal(0,1,0);
        const auto& m=shadow?world->shadows->Projection().render:
                             window.currentCamera->matrices.viewProjection;
        D3DXMATRIX transform(&m.row[0][0]);
        renderer.GetPipelineState()->SetClipPlane(0,false,&point,&normal,&transform);
    }
    void Shadows(bool) { Require(world->shadows->DrawInScene(textures)); }
    bool Cull(const Camera& camera,gpg::Vector3 center,bool& reflect) {
        return world->mesh.Cull(camera,center,0,reflect);
    }
    void Reflect(const Camera& camera) {
        auto* water=world->reflections;
        if (!water || !player) return;
        if (!water->Prepare(player->frame,world->resources,camera,Clock::fraction,
                            world->terrain,world->mesh)) { Require(false);return; }
        auto& bloom=window.bloom[head];
        auto size=owner.head.view.display;
        auto* layout=world->shadows?&world->shadows->Layout():nullptr;
        Require(water->DrawInScene(world->data,world->mesh,camera,size.width,size.height,world->sky,
                                   textures,layout,bloom.targets[1],bloom.targets[0],window.targets.depth[head]));
    }
    bool Session() const { return player!=nullptr; }
    int LocalArmy() const { return int(player->frame.localArmy); }
    void Visibility() {
        auto& mask=window.targets.visibility[head];
        if (!player->frame.vision || !mask) { Require(false);return; }
        window.vision.Draw(renderer,library,*player->frame.vision,Clock::fraction,
                           S::fogOfWarShrink,S::fogOfWarFeather,mask);
        textures.fogIntel=mask.get();
    }

    bool Depth(const Camera& camera,bool water,bool fog,bool depth) {
        auto size=owner.head.view.display;
        SceneDepth pass{head,unsigned(size.width),unsigned(size.height),S::terrain,true,water,
                        fog,depth,textures.fogIntel};
        return pass.Draw(camera,*this);
    }
    void BindDepth(unsigned h) {
        renderer.SetOutput({window.targets.linearDepth[h],window.targets.depth[h],~0u,~0u});
    }
    void Viewport(unsigned x,unsigned y,unsigned w,unsigned h,float a,float b) {
        renderer.SetViewport({x,y,w,h,a,b});
    }
    void Clear(bool c,bool d,bool s,unsigned argb,float z,unsigned mask) {
        renderer.Clear(c,d,s,argb,z,mask);
    }
    void SetOrthoDepth(gpg::Vector4 value) { Set(Key::OrthoDepth,value); }
    void Terrain(const Camera& camera,const TerrainLayer& layer) {
        Require(DrawTerrain(renderer,library,owner.Resources(),world->data,world->mesh,camera,layer,
                            S::terrainDynamicLights?DynamicLights():nullptr));
    }
    void Override(const char* name) {
        const auto& states=library.Presets().renderStates;
        auto found=name?states.find(name):states.end();
        library.SetOverride(found==states.end()?nullptr:&found->second);
    }
    void Objects(const Camera& camera,gpg::gal::RenderTarget* fog,bool water,unsigned mask) {
        world->units.Depth(camera,fog,water,mask);
    }
    void Ranges() {
        auto view=player->ranges;
        view.fraction=Clock::fraction;
        DrawRanges(window.ranges,device,library,view,head,window.currentView->CurrentCamera(),
                   window.targets.temporary[head],window.targets.visibility[head]);
    }
    bool IsHeadDepth(unsigned h) const {
        return renderer.GetHeadOutput(h).depth==window.targets.depth[h];
    }
    bool Decals(const Camera& camera,unsigned h) {
        if (!world->decals) return false;
        if (world->atlas)
            return world->decals->ProjectDecals(camera,h,textures,*world->atlas,S::terrainDynamicDecals);
        return S::terrainDynamicDecals && world->decals->ProjectDecals(camera,h,textures);
    }
    void Output(unsigned h) { renderer.SetOutput(renderer.GetHeadOutput(h)); }
    void ClearScene(bool depth,unsigned color) { renderer.Clear(true,depth,depth,color,1,0); }
    void TerrainZ(const Camera& camera) {
        TerrainTargets z;
        z.fogIntel=window.targets.visibility[head].get();
        Terrain(camera,{0,TerrainPhase::Z,false,false,z});
    }
    gpg::gal::RenderTarget* RangeTarget(bool ranges) const {
        auto n=window.ranges.pass;
        if (!ranges || !n) return nullptr;
        return ((n&1)?window.targets.temporary[head]:window.targets.visibility[head]).get();
    }
    void Terrain(const Camera& camera,bool decals,bool ranges) {
        if (!decals) textures.decalDiffuse=textures.decalNormal=nullptr;
        textures.fogIntel=RangeTarget(ranges);
        Terrain(camera,TerrainLayer::Opaque(0,textures));
    }
    void Sky(const SceneView& view) {
        SceneLayers layers{window,world->units,textures};
        view.DrawSky(layers);
    }
    void Units(const SceneView& view,bool water,bool blended) {
        SceneLayers layers{window,world->units,textures};
        view.DrawUnits(layers,water,blended);
    }
    void Effects(const Camera& camera,bool underwater) {
        if (!world->effects) return;
        world->effects->SetEnabled(S::fx);
        Require(world->effects->Draw(camera,underwater,Clock::fraction));
    }
    void BlendedTerrain(const Camera& camera) { Terrain(camera,TerrainLayer::Blended(0)); }
    void Capture() {
        auto source=device.HeadColor(head);
        auto copy=window.targets.refraction[head];
        if (!source || !copy) { Require(false);return; }
        device.Stretch(*source,*copy,nullptr,nullptr,false);
    }
    void WaterSurface(const Camera& camera,bool reflect,bool ranges) {
        auto source=window.targets.refraction[head];
        auto reflection=reflect?window.bloom[head].Target(0):nullptr;
        auto copy=source?source->GetTarget():nullptr;
        auto water=textures;
        water.depth=window.targets.linearDepth[head].get();
        water.fogIntel=RangeTarget(ranges);
        water.refraction=copy.get();
        water.reflection=reflection.get();
        Terrain(camera,TerrainLayer::Water(water));
    }
    void Selection(const Camera& camera) {
        if (!player) return;
        auto& pass=player->Selection();
        auto paint=[&](SelectionTarget& target) {
            pass.DrawConfigured(target,camera,player->ranges.orders,Clock::fraction,Clock::seconds);
        };
        if (player->selectionTarget) {
            paint(*player->selectionTarget);
        } else if (window.batch && world) {
            auto texture=[&](const char* path,unsigned border) {
                return BatchTextureCache::Get().File(world->resources,path,border);
            };
            SelectionBrush brush(*window.batch,texture,player->frame.Entries(),pass,owner.state);
            paint(brush);
        }
    }
    void Feedback() {
        const auto& m=window.currentCamera->matrices;
        if (player->feedback && window.batch)
            player->feedback->Draw(*window.batch,m.view,m.projection);
    }
    void Postprocess(bool fog,bool depth) {
        Require(world->post.CompositeHead(window,library,head,fog,depth));
    }
    bool HasRefraction() const { return world->effects && world->effects->HasRefraction(); }
    void Refract(const Camera& camera) {
        Require(world->effects->RefractInScene(camera,Clock::fraction,window.targets.refraction[head].get()));
    }
    void DiscardRefraction() { world->effects->DiscardRefraction(); }
    void Indicators(int,float fraction,float elapsed) {
        if (player && player->indicators && window.batch)
            window.currentView->Draw(*player->indicators,reinterpret_cast<std::uintptr_t>(window.batch.get()),
                                     fraction,elapsed);
    }
    void Restore(const SceneView& view) {
        SceneLayers layers{window,world->units,textures};
        view.Restore(layers);
    }
    void Debug(const SceneView& view,const DebugDraw* request) {
        if (request && window.batch)
            RenderDebugDraw(*request,*window.batch,view.camera->matrices,view.region.width,view.region.height);
    }
    void CurrentDebug(const SceneView& view) { Debug(view,player->frame.CurrentRequest().get()); }
    void PendingDebug(const SceneView& view) { Debug(view,player->frame.PendingRequest().get()); }
    void LocalDebug(const SceneView& view) { Debug(view,&window.debug); }
    void ClearDebug() { window.debug.Clear(); }
};

void SceneRenderer::DrawHead(unsigned index,const ViewportList::List& views,int row,int column) {
    auto* window=viewport?viewport.get():WRenViewport::Get();
    if (!window || &window->host!=this || index>=window->targets.heads) { good=false;return; }
    auto* shaders=dynamic_cast<ShaderPrograms*>(&Shaders());
    if (!shaders || !Device().GetRenderer()) { good=false;return; }
    good=true;
    Submission commands{*this,*window,Device(),*shaders,Renderer(),index};
    head.Submit(commands,index,views,row,column);
}
} // namespace Moho::draw
