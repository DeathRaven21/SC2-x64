#include "../src/moho/SceneRenderer.h"
#include "../src/moho/BatchAtlas.h"
#include "../src/moho/ShaderPrograms.h"
#include "cd3d_probe.h"
#undef Check

namespace scenehead {
// Exercise the real viewport bridge on a device that records calls in
// memory. No window or Direct3D context is opened by this check.
namespace gal=gpg::gal;
struct Window final : D3DWindowHost {
    bool Create(WindowHost*,int,WindowPoint,WindowSize,std::int32_t,const wchar_t*) override { return true; }
    HWND GetHandle() const override { return nullptr; }
    std::unique_ptr<D3DPaintContext> BeginPaint() override { std::abort(); }
    std::intptr_t WindowProc(unsigned,std::uintptr_t,std::intptr_t) override { std::abort(); }
};
struct Pipeline final : gal::PipelineState {
    U wire=0;
    void SetWireframe(bool on) override { Check(on);++wire; }
    void SetColorWrite(bool,bool) override { std::abort(); }
    void Defaults() override { std::abort(); }
    void Invalidate() override { std::abort(); }
    void ClearTextures() override { std::abort(); }
    void ClearTexture(DWORD) override { std::abort(); }
    void SetFog(bool,const D3DMATRIX*,float,float,D3DCOLOR) override { std::abort(); }
    void SetClipPlane(DWORD,bool,const D3DXVECTOR3*,const D3DXVECTOR3*,const D3DXMATRIX*) override {
        std::abort();
    }
    void BeforeTechnique() override { std::abort(); }
    void AfterTechnique() override { std::abort(); }
};
struct Backend final : device_test::RendererProbe {
    std::shared_ptr<Pipeline> pipeline=std::make_shared<Pipeline>();
    std::shared_ptr<gal::PipelineState> GetPipelineState() const override { return pipeline; }
    U begins=0,ends=0,viewports=0;
    void BeginScene() override { Check(begins==ends);++begins; }
    void EndScene() override { Check(begins==ends+1);++ends; }
    void SetViewport(const gal::Viewport& v) override {
        Check(v.width==640 && v.height==480);++viewports;
    }
};
struct Library final : ShaderPrograms {
    void Load() override { std::abort(); }
    bool Compile(Variant&,bool) override { std::abort(); }
    void Activate(Variant&) override { std::abort(); }
    ID3DXEffectStateManager* Manager() const override { return nullptr; }
};
struct Display final : SceneRenderer {
    Library library;
    CD3DDevice device;
    ShaderBindings& Shaders() override { return library; }
    CD3DDevice& Device() override { return device; }
    WindowSize HeadSize(unsigned) override { return {640,480}; }
};
static void DisplayCheck() {
    gal::DeviceContext context(gal::DeviceContext::D3D9);
    context.heads.resize(2);
    auto* backend=static_cast<Backend*>(gal::Device::Create<Backend,Backend>(context));
    Display d;
    d.viewport=WRenViewport::Create(std::make_unique<Window>(),nullptr,"scene",{640,480},true,d);
    using S=SceneRenderSettings;
    S::renderNothing=true;
    CD3DDevice::waterFidelity=8;
    d.DrawHead(1,{},0,0);
    Check(d.Good() && d.head.view.head==1 && d.viewport->waterQuality==3 && !backend->begins);
    S::renderNothing=false;
    S::showWireframe=true;
    U started=0,submitted=0;
    d.beginUI=[&](unsigned h) { Check(started++==h); };
    d.hud.hook=[&] { ++submitted; };
    d.viewport->Render();
    Check(d.Good() && started==2 && submitted==2 && backend->begins==2 && backend->ends==2 &&
          backend->pipeline->wire==2 && backend->viewports==2);
    d.beginUI=nullptr;
    d.hud.hook=[] { throw 15; };
    try { d.DrawHead(0,{},0,0);Check(false); } catch (int n) { Check(n==15); }
    Check(!d.viewport->currentView && !d.viewport->currentCamera && backend->ends==3);
    d.viewport.reset();
    gal::Device::Destroy();
}
} // namespace scenehead
