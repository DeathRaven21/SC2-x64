#include "RenderViewport.h"
#include "BatchAtlas.h"
#include "D3DDevice.h"
#include "MeshRenderer.h"
#include "PrimBatcher.h"
#include "SkyDome.h"
#include "UISceneDisplay.h"

namespace Moho {

CD3DDevice& RenderViewportHost::Device() { return CD3DDevice::Get(); }
gpg::gal::Renderer& RenderViewportHost::Renderer() { return *Device().GetRenderer(); }
ID3DDeviceResources& RenderViewportHost::Resources() { return *Device().GetResources(); }
ShaderBindings& RenderViewportHost::Shaders() { return *Device().GetShaders(); }
WindowSize RenderViewportHost::HeadSize(unsigned head) {
    return {int(Device().Width(head)),int(Device().Height(head))};
}
CD3DFont::Ptr RenderViewportHost::GetFont(int height,const char* face) {
    return CD3DFont::Get(height,face);
}
void RenderViewportHost::SetDisplaySize(unsigned width,unsigned height) {
    ui::SceneDisplay::Get().Resize(int(width),int(height));
}
void RenderViewportHost::InitializeRanges(RangeRenderer& r) {
    r.Initialize(Renderer(),Resources(),Shaders());
}
void RenderViewportHost::InitializeVision(draw::VisionGeometry& v) {
    v.Initialize(Renderer(),Shaders());
}
void RenderViewportHost::InitializeBloom(draw::BloomRenderer& b,unsigned head,unsigned w,unsigned h) {
    b.Initialize(Renderer(),Resources(),Shaders(),w,h,head);
}
void RenderViewportHost::ResetMeshes(bool final) { draw::MeshRenderer::Get().Reset(final); }
void RenderViewportHost::ResetCounters() { Device().ResetCounters(); }

WRenViewport::WRenViewport(std::unique_ptr<D3DWindowHost> window,WindowHost* parent,
                           const char* name,WindowSize size,bool useDual,RenderViewportHost& h)
    : WD3DViewport(std::move(window),parent,name,size),host(h),dual(useDual),targets(useDual) {}
WRenViewport::~WRenViewport() {
    if (active==this) active=nullptr;
}
std::unique_ptr<WRenViewport> WRenViewport::Create(std::unique_ptr<D3DWindowHost> window,
        WindowHost* parent,const char* name,WindowSize size,bool dual,RenderViewportHost& host) {
    return std::make_unique<WRenViewport>(std::move(window),parent,name,size,dual,host);
}
PrimitiveBatch* WRenViewport::GetPrimitiveBatch() const { return batch.get(); }

void WRenViewport::OnDeviceCreated(bool initial) {
    draw::SceneFrameTime::completed=0;
    if (initial) {
        atlas.reset(new BatchAtlas(host.Device()));
        batch.reset(new PrimBatcher(host.Device(),*atlas,host.Shaders()));
        font=host.GetFont(12,"Courier New");
    }
    auto& renderer=host.Renderer();
    const auto primary=host.HeadSize(0);
    host.InitializeRanges(ranges);
    host.InitializeVision(vision);
    shadow.Release();
    shadow.fidelity=-1;
    auto world=host.GetWorld();
    for (unsigned i=0;i<targets.heads;++i) {
        if (host.HasUI()) {
            const auto frame=host.HeadSize(i);
            host.SetFrameSize(i,frame.width,frame.height);
        }
        // The shared display uses the primary dimensions on both passes.
        host.SetDisplaySize(primary.width,primary.height);
        const auto size=host.HeadSize(i);
        unsigned w=size.width,h=size.height;
        if (!targets.refraction[i])
            targets.refraction[i]=host.Resources().CreateRenderTarget(w,h,2);
        if (!targets.depth[i]) {
            if (!renderer.GetContext().GetHead(i).sampleType)
                targets.depth[i]=renderer.GetHeadOutput(i).depth;
            else targets.depth[i]=renderer.CreateDepthStencilTarget({w,h,3});
        }
        if (!targets.linearDepth[i])
            targets.linearDepth[i]=renderer.CreateRenderTarget({w,h,7});
        host.InitializeBloom(bloom[i],i,w,h);
    }
    if (world.decals) world.decals->Prepare();
    if (world.map) targets.AllocateVisibility(renderer,world.map->Width(),world.map->Height());
}

void WRenViewport::OnDeviceLost(bool final) {
    if (final) {
        batch.reset();
        atlas.reset();
    } else if (batch) batch->ReleaseTextures();
    host.ResetMeshes(final);
    auto world=host.GetWorld();
    if (world.sky) world.sky->Release();
    if (world.decals) world.decals->ReleaseTargets();
    ranges.Reset();
    vision.Reset();
    shadow.Release();
    // The loss path visits both slots even on single-head configurations.
    for (unsigned i=0;i<2;++i) {
        bloom[i].Reset();
        targets.refraction[i].reset();
        targets.depth[i].reset();
        targets.linearDepth[i].reset();
    }
    targets.ReleaseVisibility();
}
} // namespace Moho
